#pragma once
#include "fo3-title-layout.h"
#include "ui/loading/fo3-loading-pose.h"
#include "ui/menu/fo3-menu-player.h"
namespace fo3titleui {
inline fo3menuui::Document document;
inline fo3menuui::Surface background;
inline fo3menu::Layout backgroundLayout;
inline bool backgroundAttempted = false, anchored = false;
inline int backgroundDimmed = -1;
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
  backgroundLayout = {};
  backgroundAttempted = false;
  backgroundDimmed = -1;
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
inline bool Prepare(const fo3title::Model &model) {
  if (!model.paused && !backgroundAttempted) {
    backgroundAttempted = true;
    // The verified original static background is 1024x512. Preserve its
    // aspect on the 1280x960 menu canvas; no invented 3D environment.
    auto read = [](const std::string &p, std::string &out) {
      if (p == "menus\\title-background.xml") {
        out = "<menu name='Background'><image "
              "name='Art'><filename>Interface\\Main\\main_background.dds</"
              "filename><x>0</x><y>160</y><width>1280</width><height>640</"
              "height><systemcolor>0</systemcolor></image></menu>";
        return true;
      }
      return fo3menuui::Read(p, out);
    };
    backgroundLayout.width = 1280;
    backgroundLayout.height = 960;
    fo3menuui::Measure(backgroundLayout);
    if (backgroundLayout.Load("menus\\title-background.xml", read) &&
        !background.Build(backgroundLayout))
      __android_log_print(
          ANDROID_LOG_WARN, "FalloutQuest",
          "TITLE missing original Interface/Main/main_background.dds");
  }
  const int dimmed = model.page != fo3title::Model::Page::Main;
  if (!model.paused && backgroundAttempted && backgroundDimmed != dimmed) {
    backgroundDimmed = dimmed;
    backgroundLayout.Set("Art", "brightness", dimmed ? 46. : 255.);
    background.Build(backgroundLayout);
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
inline void Render(const float *vp) {
  if (!anchored)return;
  const auto m=Screen(vp);
  fo3menuui::World(background, backgroundLayout, m.m);
  fo3menuui::World(document.surface, document.layout, m.m);
}
inline void Shutdown() {
  boundModel=nullptr;
  ClearPreview();
  document.surface.Shutdown();
  document = {};
  background.Shutdown();
  backgroundLayout = {};
  backgroundAttempted = false;
  anchored = false;
  backgroundDimmed = -1;
}
} // namespace fo3titleui
