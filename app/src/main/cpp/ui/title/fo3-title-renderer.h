#pragma once
#include "fo3-title-layout.h"
#include "ui/loading/fo3-loading-pose.h"
#include "ui/menu/fo3-menu-player.h"
namespace fo3titleui {
inline fo3menuui::Document document;
inline fo3menuui::Surface background;
inline fo3menuui::Surface fallback;
inline bool backgroundAttempted = false, fallbackAttempted = false, anchored = false;
inline fo3loadingpose::Matrix anchor;
inline void Recenter() { anchored = false; }
inline void Head(float x, float y, float z, float qx, float qy, float qz,
                 float qw) {
  if (!anchored) {
    anchor = fo3loadingpose::Anchor(x, y, z, qx, qy, qz, qw);
    anchored = true;
  }
}
inline GLuint previewTexture=0;
inline void ClearPreview() {
  if(!previewTexture)return;
  fo3menuui::Shared().dynamicImages.erase(fo3title::PreviewImage);
  glDeleteTextures(1,&previewTexture);
  previewTexture=0;
}
inline const fo3title::Model* boundModel=nullptr;
inline void Retry() {
  boundModel=nullptr;
  ClearPreview();
  document.surface.Shutdown();
  document = {};
  background.Shutdown();
  fallback.Shutdown();
  backgroundAttempted = fallbackAttempted = false;
  auto &assets = fo3menuui::Shared();
  for (auto it = assets.fonts.begin(); it != assets.fonts.end(); )
    if (!it->second.texture) it = assets.fonts.erase(it); else ++it;
  for (auto *map : {&assets.images, &assets.textures})
    for (auto it = map->begin(); it != map->end(); )
      if (!it->second.id) it = map->erase(it); else ++it;
  assets.aliases = {};
  assets.aliasesReady = false;
  fo3assets::RetryArchive(fo3assets::FalloutDataPath("Fallout - Misc.bsa"));
  for (const auto &path : fo3assets::TextureArchivePaths()) fo3assets::RetryArchive(path);
}
inline bool boundPause=false;
inline bool Prepare(const fo3title::Model &model,bool fallbackNeeded=false) {
  if (!model.paused && (!backgroundAttempted || (fallbackNeeded && !fallbackAttempted))) {
    // The NIF's visible plane is 1280 x 726, centred at y=480. Use its
    // bare projector plate behind submenus and during asynchronous setup.
    fo3hudrenderer::CachedStateGuard guard;
    glActiveTexture(GL_TEXTURE0);
    auto plate=[](fo3menuui::Surface& surface,const char* file){
      const auto image=fo3menuui::Shared().Image(file,"");
      if(!image.id)return;
      const fo3menu::Box box{0,117,1280,726};
      surface.Quad(box,box,image,0);
      surface.batches.push_back({image.id,0,6,{1,1,1},1,false});
      surface.Upload();
    };
    if(!backgroundAttempted){
      backgroundAttempted=true;
      plate(background,"Interface\\Loading\\loading_background.dds");
    }
    if(!fallbackAttempted && (fallbackNeeded || !background.vao)){
      fallbackAttempted=true;
      plate(fallback,"Interface\\Main\\main_background.dds");
    }
  }
  if (document.Ensure("menus\\options\\start_menu.xml", 1280, 960) &&
      (boundModel!=&model || boundPause!=model.paused || document.revision != model.revision)) {
    boundModel=&model;
    boundPause=model.paused;
    document.revision = model.revision;
    ClearPreview();
    if(model.page==fo3title::Model::Page::Load && model.selected<model.saves.size()){
      const auto& selected=model.saves[model.selected];
      const auto rgba=fqpreview::Image(selected.path,selected.details);
      if(!rgba.empty()){
        fo3hudrenderer::CachedStateGuard guard;
        previewTexture=fo3hudassets::UploadTexture(fqpreview::Width,fqpreview::Height,rgba.data());
        if(previewTexture)fo3menuui::Shared().dynamicImages[fo3title::PreviewImage]=previewTexture;
      }
    }
    fo3title::Bind(document.layout, model,previewTexture!=0);
    document.Build();
  }
  // Background alone is not a usable title. Require visible glyph geometry
  // on the main page, independent of optional art and decorative sprites.
  if (!document.ready || document.surface.batches.empty()) return false;
  if (model.page != fo3title::Model::Page::Main) return true;
  for (const auto &batch : document.surface.batches)
    if (batch.alpha > 0 && batch.count > 0 && batch.texture)
      for (const auto &font : fo3menuui::Shared().fonts)
        if (font.second.texture == batch.texture) return true;
  return false;
}
inline void RenderPaused(const float* mvp) {
  if(boundPause && document.ready)
    fo3menuui::World(document.surface,document.layout,mvp);
}
inline fo3loadingpose::Matrix Screen(const float *vp) {
  fo3loadingpose::Matrix view;
  std::copy(vp, vp + 16, view.m);
  auto m = fo3loadingpose::Multiply(view, anchor);
  // A comfortable 2.56 x 1.92 metre screen at 2.5 metres, fixed in tracking
  // space until recentered; both eyes share the same geometry and anchor.
  for (int i = 0; i < 12; ++i)
    m.m[i] *= 2;
  return m;
}
template<class Projector>
inline void Render(const float *vp,Projector& projector) {
  if (!anchored)return;
  const auto m=Screen(vp);
  if(!projector.Render(m)){
    const bool main=boundModel && boundModel->page==fo3title::Model::Page::Main;
    auto& plate=(!background.vao || (main && projector.failed && fallback.vao))?fallback:background;
    fo3menuui::World(plate,document.layout,m.m);
  }
  fo3menuui::World(document.surface, document.layout, m.m);
}
inline void Shutdown() {
  boundModel=nullptr;
  ClearPreview();
  document.surface.Shutdown();
  document = {};
  background.Shutdown();
  fallback.Shutdown();
  backgroundAttempted = fallbackAttempted = false;
  anchored = false;
}
} // namespace fo3titleui
