// Each frame slot owns a prefix command buffer. Only meshes actually used by
// a colour draw dispatch here. The prefix and graphics share one submission.
bool poseEnabled=false,poseRecording=false,poseDispatched=false;
VkDescriptorSetLayout poseSetLayout{};
VkPipelineLayout poseLayout{};
VkPipeline posePipeline{};
VkDeviceSize poseBytesUsed=0;
static constexpr VkDeviceSize PoseBudget=96ull*1024*1024;
struct PosedStream { Buffer buffer; std::vector<fqskin::PaletteRow> palette; };
struct BodyCache {
    PosedStream streams[2];
    unsigned latest=0;uint64_t revision=0;
    uint64_t lastUse=0;
};
std::unordered_map<uint32_t,BodyCache> bodies;
void DropBody(BodyCache& body){
    for(auto& stream:body.streams){
        poseBytesUsed-=stream.buffer.size;
        Retire(stream.buffer);
    }
}
void ForgetBody(uint32_t mesh){
    auto it=bodies.find(mesh);
    if(it!=bodies.end()){DropBody(it->second);bodies.erase(it);}
}
void CreatePosePipeline(){
    std::array<VkDescriptorSetLayoutBinding,4> bindings{};
    for(unsigned i=0;i<4;++i)bindings[i]={i,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
    VkDescriptorSetLayoutCreateInfo setInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    setInfo.bindingCount=4;setInfo.pBindings=bindings.data();
    Check(vkCreateDescriptorSetLayout(device,&setInfo,nullptr,&poseSetLayout),"body pose descriptor layout");
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT,0,12};
    VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    layout.setLayoutCount=1;layout.pSetLayouts=&poseSetLayout;layout.pushConstantRangeCount=1;layout.pPushConstantRanges=&range;
    Check(vkCreatePipelineLayout(device,&layout,nullptr,&poseLayout),"body pose pipeline layout");
    VkShaderModuleCreateInfo moduleInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    moduleInfo.codeSize=sizeof(shaders::body_pose_comp);moduleInfo.pCode=shaders::body_pose_comp;
    VkShaderModule module{};
    Check(vkCreateShaderModule(device,&moduleInfo,nullptr,&module),"body pose shader");
    VkComputePipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    pipeline.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    pipeline.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;pipeline.stage.module=module;pipeline.stage.pName="main";pipeline.layout=poseLayout;
    auto result=vkCreateComputePipelines(device,pipelineCache,1,&pipeline,nullptr,&posePipeline);
    vkDestroyShaderModule(device,module,nullptr);Check(result,"body pose pipeline");
}
void BeginPoses(){
    poseRecording=false;poseDispatched=false;
    if(!poseEnabled||offscreen||loadingFrame)return;
    auto& slot=frameSlots[activeSlot];
    if(!slot.poseCommands){
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ai.commandPool=pool;ai.commandBufferCount=1;ai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        Check(vkAllocateCommandBuffers(device,&ai,&slot.poseCommands),"body pose command buffer");
    }
    if(!slot.poseDescriptors){
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,4096};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pi.poolSizeCount=1;pi.pPoolSizes=&size;pi.maxSets=1024;
        Check(vkCreateDescriptorPool(device,&pi,nullptr,&slot.poseDescriptors),"body pose descriptor pool");
    }
    Check(vkResetDescriptorPool(device,slot.poseDescriptors,0),"reset body pose descriptors");
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    Check(vkBeginCommandBuffer(slot.poseCommands,&bi),"begin body pose commands");
    poseRecording=true;slot.poseSets=0;
    for(auto it=bodies.begin();it!=bodies.end();){
        if(it->second.lastUse+8<submissionSerial){DropBody(it->second);it=bodies.erase(it);}
        else ++it;
    }
}
VkBuffer PosedFor(const BodyCache& body,const std::vector<fqskin::PaletteRow>& palette)const{
    for(const auto& stream:body.streams)
        if(stream.buffer.buffer&&stream.palette==palette)return stream.buffer.buffer;
    return VK_NULL_HANDLE;
}
VkBuffer CacheBody(uint32_t id,const MeshData& mesh){
    if(!poseRecording||mesh.bodyPalette.empty()||mesh.stride!=18)return VK_NULL_HANDLE;
    const uint32_t vertices=uint32_t(mesh.vertices.size/(mesh.compact?sizeof(CompactNifVertex):72));
    const VkDeviceSize bytes=VkDeviceSize(vertices)*72;
    const auto paletteBytes=mesh.bodyPalette.size()*sizeof(fqskin::PaletteRow);
    const auto maxRange=properties.limits.maxStorageBufferRange;
    const uint32_t jobs=mesh.sparseCount?mesh.sparseCount:vertices;
    const auto tail=((mesh.sparseCount+3ull)/4)*16;
    if(!vertices||jobs>vertices||mesh.skin.size!=vertices*32ull+tail||bytes>maxRange||mesh.skin.size>maxRange||paletteBytes>maxRange||
       (jobs+63)/64>properties.limits.maxComputeWorkGroupCount[0])return VK_NULL_HANDLE;
    auto& body=bodies[id];
    const auto serial=submissionSerial+1;
    if(body.revision==mesh.poseRevision&&body.streams[body.latest].buffer.buffer){
        body.lastUse=serial;
        if(fqperf::capture.recording)++fqperf::capture.current.bodyPoseHits;
        return body.streams[body.latest].buffer.buffer;
    }
    // Never overwrite a stream already referenced by this graphics recording.
    if(body.lastUse==serial)return VK_NULL_HANDLE;
    auto& slot=frameSlots[activeSlot];
    auto& dest=body.streams[1-body.latest];
    const auto alignment=std::max<VkDeviceSize>(16,properties.limits.minStorageBufferOffsetAlignment);
    auto offset=(cursor+alignment-1)&~(alignment-1);
    if(offset+paletteBytes+1024*1024>arena.size||slot.poseSets>=1024)return VK_NULL_HANDLE;
    if(!dest.buffer.buffer){
        if(poseBytesUsed+bytes>PoseBudget)return VK_NULL_HANDLE;
        try{dest.buffer=MakeBuffer(bytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,false);}
        catch(const std::exception&){return VK_NULL_HANDLE;}
        poseBytesUsed+=bytes;
    }
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool=slot.poseDescriptors;ai.descriptorSetCount=1;ai.pSetLayouts=&poseSetLayout;
    VkDescriptorSet set{};
    if(vkAllocateDescriptorSets(device,&ai,&set)!=VK_SUCCESS)return VK_NULL_HANDLE;
    ++slot.poseSets;
    std::memcpy(static_cast<char*>(arena.mapped)+offset,mesh.bodyPalette.data(),paletteBytes);cursor=offset+paletteBytes;
    const VkDescriptorBufferInfo buffers[]{{mesh.vertices.buffer,0,mesh.vertices.size},{mesh.skin.buffer,0,mesh.skin.size},{arena.buffer,offset,paletteBytes},{dest.buffer.buffer,0,bytes}};
    VkWriteDescriptorSet writes[4]{};
    for(unsigned i=0;i<4;++i){auto& w=writes[i];w.sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;w.dstSet=set;w.dstBinding=i;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;w.pBufferInfo=&buffers[i];}
    vkUpdateDescriptorSets(device,4,writes,0,nullptr);
    auto cb=slot.poseCommands;
    if(!poseDispatched){
        VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};b.srcAccessMask=VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;b.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
        vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&b,0,nullptr,0,nullptr);
        if(passTiming&&timestamps){
            vkCmdWriteTimestamp(cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,timestamps,4);
            gpuSpans.push_back({BodyPose,4,6});
        }
        vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,posePipeline);poseDispatched=true;
    }
    vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,poseLayout,0,1,&set,0,nullptr);
    const uint32_t constants[]{jobs,uint32_t(mesh.compact),mesh.sparseCount?vertices*2u:0u};
    vkCmdPushConstants(cb,poseLayout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(constants),constants);
    vkCmdDispatch(cb,(jobs+63)/64,1,1);
    dest.palette=mesh.bodyPalette;body.latest=1-body.latest;body.revision=mesh.poseRevision;body.lastUse=serial;
    if(fqperf::capture.recording){
        fqperf::capture.current.bodyPoseVertices+=jobs;
        fqperf::capture.current.poseVerticesSkipped+=vertices-jobs;
    }
    return dest.buffer.buffer;
}
