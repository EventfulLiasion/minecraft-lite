#pragma once

// Tiny stb_image-compatible surface for this project.
// The game uses the familiar stbi_load/stbi_image_free calls, while the
// implementation in stb_image.cpp uses Windows Imaging Component to decode PNGs.
unsigned char* stbi_load(const char* filename, int* x, int* y, int* channels_in_file, int desired_channels);
void stbi_image_free(void* data);
