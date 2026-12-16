// SPDX-License-Identifier: GPL-3.0-only
// The GPU's picture (port/gpu_picture.cpp: SDL's GPU API, storage buffers) is not on the Pandory DX (OpenGL ES 2, SDL 2.0.7): the CPU
// draws the picture (video/native_render.cpp) and the presenter's renderer shows it. This is GpuPicture with nothing to open.
#include "gpu_picture.h"

namespace port {
GpuPicture::~GpuPicture() {}
bool GpuPicture::Open(SDL_GPUDevice *, const uint8_t *, size_t, std::string &error) { error = "no GPU picture on this build"; return false; }
bool GpuPicture::SetExtraGraphics(const uint8_t *, size_t, std::string &error) { error = "no GPU picture on this build"; return false; }
void GpuPicture::Close() {}
bool GpuPicture::Drawable(const cps2recomp::NativeVideo::FrameData &) { return false; }
void GpuPicture::Draw(SDL_GPUCommandBuffer *, const cps2recomp::NativeVideo::FrameData &) {}
void GpuPicture::Keep(const cps2recomp::NativeVideo::FrameData &) {}
SDL_GPUTexture *GpuPicture::DrawKept(SDL_GPUCommandBuffer *, const uint32_t *, bool) { return nullptr; }
void GpuPicture::Check(const cps2recomp::NativeVideo::FrameData &) {}
void GpuPicture::CheckShown(const uint32_t *, const uint32_t *, int) {}
bool GpuPicture::Report(FILE *) const { return true; }
bool GpuPicture::MakePipelines(std::string &error) { error = "no GPU picture on this build"; return false; }
bool GpuPicture::DrawKeptPicture(SDL_GPUCommandBuffer *) { return false; }
GpuPicture *GpuPicture::LatestGuest() const { return nullptr; }
} // namespace port
