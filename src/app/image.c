#include "image.h"
#include <objbase.h>
#include <stdlib.h>
#include <wincodec.h>

bool cw_image_load_wic(LPCWSTR path, CW_Image* out) {
    if (path == NULL || out == NULL) return false;
    *out = (CW_Image){0};

    IWICImagingFactory* factory = NULL;
    IWICBitmapDecoder* decoder = NULL;
    IWICBitmapFrameDecode* frame = NULL;
    IWICFormatConverter* converter = NULL;

    uint32_t* pixels = NULL;
    UINT w = 0, h = 0;
    bool result = false;
    HRESULT hr = S_OK;

    hr = CoCreateInstance(
        &CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (void**)&factory);
    if (FAILED(hr)) goto cleanup;
    hr = factory->lpVtbl->CreateDecoderFromFilename(
        factory, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) goto cleanup;

    hr = decoder->lpVtbl->GetFrame(decoder, 0, &frame);
    if (FAILED(hr)) goto cleanup;
    hr = frame->lpVtbl->GetSize(frame, &w, &h);
    if (FAILED(hr)) goto cleanup;
    if (w == 0 || h == 0 || w > (UINT)INT_MAX || h > (UINT)INT_MAX) {
        goto cleanup;
    }

    hr = factory->lpVtbl->CreateFormatConverter(factory, &converter);
    if (FAILED(hr)) goto cleanup;

    hr = converter->lpVtbl->Initialize(
        converter, (IWICBitmapSource*)frame, &GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, NULL, 0.0,
        WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) goto cleanup;

    const uint64_t stride = (uint64_t)w * 4u;
    const uint64_t byte_count = stride * h;
    if (byte_count > SIZE_MAX || byte_count > UINT_MAX) goto cleanup;

    pixels = (uint32_t*)malloc((size_t)byte_count);
    if (pixels == NULL) goto cleanup;
    hr = converter->lpVtbl->CopyPixels(converter, NULL, (UINT)stride, (UINT)byte_count, (BYTE*)pixels);
    if (FAILED(hr)) goto cleanup;

    *out = (CW_Image){
        .pixels = pixels,
        .w = (int)w,
        .h = (int)h,
    };
    pixels = NULL;
    result = true;

cleanup:
    if (converter != NULL) converter->lpVtbl->Release(converter);
    if (frame != NULL) frame->lpVtbl->Release(frame);
    if (decoder != NULL) decoder->lpVtbl->Release(decoder);
    if (factory != NULL) factory->lpVtbl->Release(factory);
    free(pixels);
    return result;
}

void cw_image_destroy(CW_Image* img) {
    if (img == NULL) return;
    free(img->pixels);
    *img = (CW_Image){0};
}
