#include "stb_image.h"

#include <windows.h>
#include <wincodec.h>

#include <cstdlib>
#include <cstring>
#include <string>

#pragma comment(lib, "windowscodecs.lib")

static std::wstring widenPath(const char* path) {
    int needed = MultiByteToWideChar(CP_UTF8, 0, path, -1, nullptr, 0);
    std::wstring wide(needed > 0 ? needed - 1 : 0, L'\0');
    if (needed > 0) MultiByteToWideChar(CP_UTF8, 0, path, -1, wide.data(), needed);
    return wide;
}

unsigned char* stbi_load(const char* filename, int* x, int* y, int* channels_in_file, int desired_channels) {
    if (!filename || desired_channels != 4) return nullptr;

    static HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    static bool comReady = SUCCEEDED(comResult) || comResult == RPC_E_CHANGED_MODE;

    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    unsigned char* pixels = nullptr;

    if (!comReady) return nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&factory));
    std::wstring wide = widenPath(filename);
    if (SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(wide.c_str(), nullptr, GENERIC_READ,
                                                               WICDecodeMetadataCacheOnLoad, &decoder);
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA,
                                                  WICBitmapDitherTypeNone, nullptr, 0.0,
                                                  WICBitmapPaletteTypeCustom);

    UINT width = 0, height = 0;
    if (SUCCEEDED(hr)) hr = converter->GetSize(&width, &height);
    if (SUCCEEDED(hr)) {
        size_t byteCount = size_t(width) * size_t(height) * 4;
        pixels = static_cast<unsigned char*>(std::malloc(byteCount));
        if (!pixels) hr = E_OUTOFMEMORY;
        else hr = converter->CopyPixels(nullptr, width * 4, UINT(byteCount), pixels);
    }

    if (FAILED(hr)) {
        std::free(pixels);
        pixels = nullptr;
    } else {
        if (x) *x = int(width);
        if (y) *y = int(height);
        if (channels_in_file) *channels_in_file = 4;
    }

    if (converter) converter->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (factory) factory->Release();
    return pixels;
}

void stbi_image_free(void* data) {
    std::free(data);
}
