#pragma once
#include <windows.h>
#include <propsys.h>
#include <thumbcache.h>

// {960E4ACC-DDCC-4E0E-8A59-9D09909144F0}
inline constexpr CLSID CLSID_FitsThumbProvider = {
    0x960e4acc, 0xddcc, 0x4e0e, {0x8a, 0x59, 0x9d, 0x09, 0x90, 0x91, 0x44, 0xf0}};
inline constexpr wchar_t kClsidString[] = L"{960E4ACC-DDCC-4E0E-8A59-9D09909144F0}";

void DllAddRef();
void DllRelease();

class FitsThumbProvider : public IInitializeWithStream, public IThumbnailProvider {
public:
    FitsThumbProvider();

    // IUnknown
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    IFACEMETHODIMP_(ULONG) AddRef() override;
    IFACEMETHODIMP_(ULONG) Release() override;

    // IInitializeWithStream
    IFACEMETHODIMP Initialize(IStream* stream, DWORD grfMode) override;

    // IThumbnailProvider
    IFACEMETHODIMP GetThumbnail(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) override;

private:
    ~FitsThumbProvider();
    LONG m_ref;
    IStream* m_stream;
};
