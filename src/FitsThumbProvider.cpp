#include "FitsThumbProvider.h"

#include <shlwapi.h>

#include <cstring>
#include <new>

#include "render.h"

namespace {

// Adaptateur IStream -> fits::ByteSource.
class StreamSource : public fits::ByteSource {
public:
    explicit StreamSource(IStream* s) : m_s(s) {}
    bool read(uint64_t offset, void* buf, size_t n) override {
        LARGE_INTEGER pos;
        pos.QuadPart = LONGLONG(offset);
        if (FAILED(m_s->Seek(pos, STREAM_SEEK_SET, nullptr))) return false;
        auto* p = static_cast<unsigned char*>(buf);
        while (n > 0) {
            ULONG chunk = n > 0x10000000 ? 0x10000000 : ULONG(n);
            ULONG got = 0;
            HRESULT hr = m_s->Read(p, chunk, &got);
            if (FAILED(hr) || got == 0) return false;
            p += got;
            n -= got;
        }
        return true;
    }

private:
    IStream* m_s;
};

} // namespace

FitsThumbProvider::FitsThumbProvider() : m_ref(1), m_stream(nullptr) { DllAddRef(); }

FitsThumbProvider::~FitsThumbProvider() {
    if (m_stream) m_stream->Release();
    DllRelease();
}

IFACEMETHODIMP FitsThumbProvider::QueryInterface(REFIID riid, void** ppv) {
#pragma warning(push)
#pragma warning(disable : 4838)
    static const QITAB qit[] = {
        QITABENT(FitsThumbProvider, IInitializeWithStream),
        QITABENT(FitsThumbProvider, IThumbnailProvider),
        {nullptr, 0},
    };
#pragma warning(pop)
    return QISearch(this, qit, riid, ppv);
}

IFACEMETHODIMP_(ULONG) FitsThumbProvider::AddRef() { return InterlockedIncrement(&m_ref); }

IFACEMETHODIMP_(ULONG) FitsThumbProvider::Release() {
    ULONG r = InterlockedDecrement(&m_ref);
    if (r == 0) delete this;
    return r;
}

IFACEMETHODIMP FitsThumbProvider::Initialize(IStream* stream, DWORD) {
    if (!stream) return E_INVALIDARG;
    if (m_stream) return HRESULT_FROM_WIN32(ERROR_ALREADY_INITIALIZED);
    m_stream = stream;
    m_stream->AddRef();
    return S_OK;
}

IFACEMETHODIMP FitsThumbProvider::GetThumbnail(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) {
    if (!phbmp || !pdwAlpha) return E_POINTER;
    *phbmp = nullptr;
    *pdwAlpha = WTSAT_RGB;
    if (!m_stream) return E_UNEXPECTED;

    try {
        StreamSource src(m_stream);
        fits::Bitmap bmp;
        std::string err;
        if (!fits::renderThumbnail(src, int(cx), bmp, &err)) return E_FAIL;

        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = bmp.width;
        bmi.bmiHeader.biHeight = -bmp.height;  // de haut en bas
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HBITMAP hbmp = CreateDIBSection(nullptr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!hbmp) return E_OUTOFMEMORY;
        std::memcpy(bits, bmp.bgra.data(), bmp.bgra.size());
        *phbmp = hbmp;
        return S_OK;
    } catch (const std::bad_alloc&) {
        return E_OUTOFMEMORY;
    } catch (...) {
        return E_FAIL;
    }
}
