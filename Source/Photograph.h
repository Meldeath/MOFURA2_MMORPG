#pragma once
#include "Common.h"
#include <wincodec.h>

inline bool photograph(const fs::path &path, UINT width, UINT height, UINT stride, BYTE *rgba) {
    HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    struct Guard {
        HRESULT init;
        ~Guard() {
            if (SUCCEEDED(init))
                CoUninitialize();
        }
    } guard{co};
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    vector<BYTE> pixels(width * height * 3);
    for (UINT y = 0; y < height; y++)
        for (UINT x = 0; x < width; x++) {
            auto *b = &pixels[3 * (y * width + x)];
            auto *a = rgba + y * stride + 4 * x;
            b[0] = a[2];
            b[1] = a[1];
            b[2] = a[0];
        }
    auto fmt = GUID_WICPixelFormat24bppBGR;
    return SUCCEEDED(
               CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
           SUCCEEDED(factory->CreateStream(&stream)) &&
           SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
           SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
           SUCCEEDED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) &&
           SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
           SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&fmt)) &&
           IsEqualGUID(fmt, GUID_WICPixelFormat24bppBGR) &&
           SUCCEEDED(frame->WritePixels(height, width * 3, UINT(pixels.size()), pixels.data())) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
