/* What platform_3ds.cpp needs from the GPU renderer (gfx_3ds.cpp) */
#pragma once

bool gfx_gpu_init(void);
void gfx_gpu_exit(void);
void gfx_gpu_begin(void);     /* starts the frame if needed */
void gfx_gpu_present(void);
int gfx_gpu_vertices(void);   /* used by the last frame */
