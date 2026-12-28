// A one-shot film pass works even when the normal output belongs to OpenXR.
// Keep the original eye aspect, then crop eye zero to the StartMenu's 16:9 box.
void CapturePreview(const std::vector<VkDescriptorImageInfo>& images) {
    auto& slot=frameSlots[activeSlot];
    constexpr uint32_t w=fqpreview::Width,h=fqpreview::Height;
    const uint32_t fullH=std::max(h,(w*height+width/2)/width);
    const uint32_t fullW=std::max(w,(h*width+height/2)/height);
    try {
        MakePostTarget(slot.saveTarget,fullW,fullH);
        slot.saveRead=MakeBuffer(fqpreview::Pixels*8,VK_BUFFER_USAGE_TRANSFER_DST_BIT,true);
        PostDraw(8,slot.saveTarget,images,splitPostValues);
    } catch(const std::exception& e) {
        Destroy(slot.saveRead);DestroyPost(slot.saveTarget);
        fqpreview::Take();
        VKLOG("FQVK save preview unavailable: %s",e.what());
        return;
    }
    PostBarrier(slot.saveTarget.image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_TRANSFER_READ_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy copy{};
    copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
    copy.imageOffset={int32_t((fullW-w)/2),int32_t((fullH-h)/2),0};
    copy.imageExtent={w,h,1};
    vkCmdCopyImageToBuffer(command,slot.saveTarget.image.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           slot.saveRead.buffer,1,&copy);
    VkBufferMemoryBarrier host{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
    host.buffer=slot.saveRead.buffer;host.size=VK_WHOLE_SIZE;
    host.srcQueueFamilyIndex=host.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
    host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
    vkCmdPipelineBarrier(command,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,
                         0,0,nullptr,1,&host,0,nullptr);
    slot.saveShot=fqpreview::Take();
}

// PollFrames has already observed this slot's graphics fence. No extra wait.
void FinishPreview(FrameSlot& slot) {
    if(!slot.saveShot)return;
    try {
        std::vector<uint16_t> pixels(fqpreview::Pixels*4);
        std::memcpy(pixels.data(),slot.saveRead.mapped,pixels.size()*sizeof(uint16_t));
        fqpreview::writer=std::async(std::launch::async,[shot=std::move(slot.saveShot),pixels=std::move(pixels)]{
            std::vector<uint8_t> rgb(fqpreview::Pixels*3);
            for(size_t i=0;i<fqpreview::Pixels;++i)
                for(size_t c=0;c<3;++c)rgb[3*i+c]=fqpreview::Display(Half(pixels[4*i+c]));
            const bool saved=fqpreview::WriteImage(shot,rgb);
            VKLOG("FQVK save preview number=%u written=%d",shot.details.number,int(saved));
        });
    } catch(const std::exception& e) {
        VKLOG("FQVK save preview skipped: %s",e.what());
    }
    slot.saveShot={};
    Destroy(slot.saveRead);DestroyPost(slot.saveTarget);
}
