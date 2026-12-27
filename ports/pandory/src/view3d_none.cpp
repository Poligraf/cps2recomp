// SPDX-License-Identifier: GPL-3.0-only
// The picture in 3D (port/view3d.cpp: SDL's GPU API) is not on the Pandory DX (OpenGL ES 2, SDL 2.0.7): it never opens.
#include "view3d.h"

namespace port {
View3D::~View3D() {}
void View3D::Open(SceneExport::Scene &&, bool) { m_error = "the 3D view is not on this build"; }
void View3D::SetScene(SceneExport::Scene &&) {}
void View3D::Close() {}
void View3D::Play() {}
void View3D::Stop() {}
bool View3D::Event(const SDL_Event &, SDL_Window *) { return false; }
void View3D::Step(bool) {}
SDL_GPUTexture *View3D::Draw(SDL_GPUCommandBuffer *, SDL_GPUDevice *, int, int, const SDL_FRect &) { return nullptr; }
bool View3D::Picture(SDL_GPUDevice *, int, int, const SDL_FRect &, bool, std::vector<uint32_t> &) { return false; }
void View3D::TakePhoto(SDL_GPUDevice *, int, int, const SDL_FRect &) {}
void View3D::Release() {}
void View3D::Place(float, float, float, bool) {}
} // namespace port
