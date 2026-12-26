#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <objbase.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <atomic>
#include <mutex>
#include <thread>
#include <string>
#include <cstring>
#include <cmath>

using Microsoft::WRL::ComPtr;

enum class CaptureBackend : int {
    Idle = 0,
    DXGI = 1,
    GDI  = 2,
    Error = 3
};

struct CaptureParams {
    std::wstring sourceDevice;
    HMONITOR     sourceMonitor = nullptr;
    RECT         sourceBounds{};
    int          fps = 30;
    bool         showCursor = true;
};

class MonitorCapture {
public:
    MonitorCapture() {
        m_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    }
    ~MonitorCapture() {
        Stop();
        if (m_stopEvent) CloseHandle(m_stopEvent);
    }

    MonitorCapture(const MonitorCapture&) = delete;
    MonitorCapture& operator=(const MonitorCapture&) = delete;

    void Start(HWND hwnd, const CaptureParams& params) {
        Stop();
        m_hwnd = hwnd;
        {
            std::lock_guard<std::mutex> lk(m_mutex);
            m_params = params;
            RECT rc{};
            GetClientRect(hwnd, &rc);
            m_pendingW = (rc.right - rc.left) > 0 ? (rc.right - rc.left) : 320;
            m_pendingH = (rc.bottom - rc.top) > 0 ? (rc.bottom - rc.top) : 180;
            m_resizeDirty = true;
        }
        ResetEvent(m_stopEvent);
        m_running = true;
        m_thread = std::thread(&MonitorCapture::ThreadMain, this);
    }

    void Stop() {
        m_running = false;
        if (m_stopEvent) SetEvent(m_stopEvent);
        if (m_thread.joinable()) {
            m_thread.join();
        }
        m_backend = CaptureBackend::Idle;
    }

    void UpdateParams(const CaptureParams& params, bool forceReinitSource) {
        std::lock_guard<std::mutex> lk(m_mutex);
        bool devChanged = _wcsicmp(m_params.sourceDevice.c_str(), params.sourceDevice.c_str()) != 0;
        m_params = params;
        if (forceReinitSource || devChanged) {
            m_reinitDirty = true;
        }
        m_redrawDirty = true;
    }

    void NotifyResize(int w, int h) {
        if (w < 16) w = 16;
        if (h < 16) h = 16;
        std::lock_guard<std::mutex> lk(m_mutex);
        m_pendingW = w;
        m_pendingH = h;
        m_resizeDirty = true;
        m_redrawDirty = true;
    }

    void RequestRedraw() {
        std::lock_guard<std::mutex> lk(m_mutex);
        m_redrawDirty = true;
    }

    bool IsRunning() const { return m_running.load(); }
    CaptureBackend GetBackend() const { return m_backend.load(); }

    // Returns rotated source dimensions if known, else fallback from RECT
    void GetSourceSize(int& w, int& h) const {
        w = m_srcW.load();
        h = m_srcH.load();
    }

    std::wstring GetLastDxgiError() {
        std::lock_guard<std::mutex> lk(m_mutex);
        return m_lastDxgiErr;
    }

private:
    struct ShaderCB {
        float texSize[2];
        float viewSize[2];
        float cursorUv[2];   // normalized 0..1 in final displayed orientation, <0 if hidden
        int   rotation;      // 0=0, 1=90, 2=180, 3=270 (DXGI_MODE_ROTATION - 1)
        int   showCursor;
    };

    HWND                  m_hwnd = nullptr;
    HANDLE                m_stopEvent = nullptr;
    std::thread           m_thread;
    std::atomic<bool>     m_running{false};
    std::atomic<CaptureBackend> m_backend{CaptureBackend::Idle};
    std::atomic<int>      m_srcW{0};
    std::atomic<int>      m_srcH{0};

    std::mutex            m_mutex;
    CaptureParams         m_params;
    std::wstring          m_lastDxgiErr;
    HRESULT               m_lastDxgiHr = S_OK;
    int                   m_pendingW = 400;
    int                   m_pendingH = 225;
    bool                  m_resizeDirty = false;
    bool                  m_reinitDirty = false;
    bool                  m_redrawDirty = false;

    // D3D11 / DXGI state (owned strictly by worker thread)
    ComPtr<ID3D11Device>           m_device;
    ComPtr<ID3D11DeviceContext>    m_ctx;
    ComPtr<IDXGISwapChain>         m_swapChain;
    ComPtr<ID3D11RenderTargetView> m_rtv;
    ComPtr<IDXGIOutputDuplication> m_dupl;
    ComPtr<ID3D11Texture2D>        m_cachedTex;
    ComPtr<ID3D11ShaderResourceView> m_cachedSrv;
    ComPtr<ID3D11VertexShader>     m_vs;
    ComPtr<ID3D11PixelShader>      m_ps;
    ComPtr<ID3D11SamplerState>     m_sampler;
    ComPtr<ID3D11Buffer>           m_cb;

    UINT  m_swapW = 0, m_swapH = 0;
    UINT  m_texW = 0,  m_texH = 0;
    int   m_rotation = 0; // 0..3
    RECT  m_desktopCoords{};
    bool  m_hasFrame = false;
    int   m_lastCursorScreenX = -1, m_lastCursorScreenY = -1;

    // GDI fallback buffers
    HDC     m_memDC = nullptr;
    HBITMAP m_dib = nullptr;
    int     m_dibW = 0, m_dibH = 0;

    static constexpr const char* kShaderSrc = R"(
cbuffer Params : register(b0) {
    float2 texSize;
    float2 viewSize;
    float2 cursorUv;
    int    rotation;
    int    showCursor;
};

Texture2D    srcTex : register(t0);
SamplerState srcSmp : register(s0);

struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

VSOut VSMain(uint vid : SV_VertexID) {
    VSOut o;
    float2 uv = float2((vid << 1) & 2, vid & 2);
    o.pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    o.uv  = uv;
    return o;
}

float2 MapRotation(float2 uv, int rot) {
    if (rot == 1) return float2(uv.y, 1.0 - uv.x);        // 90 CW
    if (rot == 2) return float2(1.0 - uv.x, 1.0 - uv.y);  // 180
    if (rot == 3) return float2(1.0 - uv.y, uv.x);        // 270 CW
    return uv;
}

float4 SampleCrisp(float2 uv) {
    float2 mapped = MapRotation(uv, rotation);
    // Calculate downscale ratio; use 4-tap supersampled bilinear when downscaling heavily
    float2 scale = texSize / max(viewSize, float2(1.0, 1.0));
    if (rotation == 1 || rotation == 3) {
        scale = texSize.yx / max(viewSize, float2(1.0, 1.0));
    }
    if (max(scale.x, scale.y) > 2.2) {
        float2 off = 0.25 / max(viewSize, float2(1.0, 1.0));
        float4 c0 = srcTex.Sample(srcSmp, MapRotation(uv + float2(-off.x, -off.y), rotation));
        float4 c1 = srcTex.Sample(srcSmp, MapRotation(uv + float2( off.x, -off.y), rotation));
        float4 c2 = srcTex.Sample(srcSmp, MapRotation(uv + float2(-off.x,  off.y), rotation));
        float4 c3 = srcTex.Sample(srcSmp, MapRotation(uv + float2( off.x,  off.y), rotation));
        return (c0 + c1 + c2 + c3) * 0.25;
    }
    return srcTex.Sample(srcSmp, mapped);
}

float4 PSMain(VSOut i) : SV_Target {
    float3 col = SampleCrisp(i.uv).rgb;

    // Optional live cursor arrow/dot marker
    if (showCursor != 0 && cursorUv.x >= 0.0 && cursorUv.y >= 0.0 &&
        cursorUv.x <= 1.0 && cursorUv.y <= 1.0) {
        float2 px = (i.uv - cursorUv) * viewSize;
        // Crisp minimalist cursor pointer triangle (pointing to top-left tip at 0,0)
        float dist = length(px);
        if (dist < 14.0 && px.x >= -1.5 && px.y >= -1.5) {
            float d = px.x + px.y;
            bool inOuter = (px.x >= -1.2 && px.y >= -1.2 && d <= 12.0 &&
                            px.y <= px.x * 2.6 + 2.0 && px.x <= px.y * 2.6 + 2.0);
            bool inInner = (px.x >= 0.0 && px.y >= 0.0 && d <= 9.8 &&
                            px.y <= px.x * 2.2 + 0.6 && px.x <= px.y * 2.2 + 0.6);
            if (inInner) {
                col = float3(1.0, 1.0, 1.0);
            } else if (inOuter) {
                col = float3(0.08, 0.08, 0.10);
            }
        }
    }

    // Subtle 1px dark slate border so dark screens still pop in bottom-right corner
    float2 p = i.uv * viewSize;
    if (p.x < 1.0 || p.y < 1.0 || p.x > viewSize.x - 1.0 || p.y > viewSize.y - 1.0) {
        col = lerp(col, float3(0.32, 0.37, 0.46), 0.75);
    }

    return float4(col, 1.0);
}
)";

    void ReleaseDXGI() {
        m_dupl.Reset();
        m_cachedSrv.Reset();
        m_cachedTex.Reset();
        m_rtv.Reset();
        m_swapChain.Reset();
        m_cb.Reset();
        m_sampler.Reset();
        m_ps.Reset();
        m_vs.Reset();
        m_ctx.Reset();
        m_device.Reset();
        m_swapW = m_swapH = 0;
        m_texW = m_texH = 0;
        m_hasFrame = false;
    }

    void ReleaseGDI() {
        if (m_dib) { DeleteObject(m_dib); m_dib = nullptr; }
        if (m_memDC) { DeleteDC(m_memDC); m_memDC = nullptr; }
        m_dibW = m_dibH = 0;
    }

    void SetDxgiErr(const wchar_t* step, HRESULT hr = 0) {
        wchar_t buf[192];
        swprintf(buf, 192, L"%ls (hr=0x%08lX)", step, (unsigned long)hr);
        std::lock_guard<std::mutex> lk(m_mutex);
        m_lastDxgiErr = buf;
        m_lastDxgiHr = hr;
    }

    bool CompileShaders() {
        ComPtr<ID3DBlob> vsBlob, psBlob, err;
        HRESULT hr = D3DCompile(kShaderSrc, strlen(kShaderSrc), "pip.hlsl", nullptr, nullptr,
                                "VSMain", "vs_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                                &vsBlob, &err);
        if (FAILED(hr)) { SetDxgiErr(L"D3DCompile VS", hr); return false; }

        hr = D3DCompile(kShaderSrc, strlen(kShaderSrc), "pip.hlsl", nullptr, nullptr,
                        "PSMain", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                        &psBlob, &err);
        if (FAILED(hr)) { SetDxgiErr(L"D3DCompile PS", hr); return false; }

        hr = m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                          nullptr, &m_vs);
        if (FAILED(hr)) { SetDxgiErr(L"CreateVS", hr); return false; }

        hr = m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
                                         nullptr, &m_ps);
        if (FAILED(hr)) { SetDxgiErr(L"CreatePS", hr); return false; }

        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        hr = m_device->CreateSamplerState(&sd, &m_sampler);
        if (FAILED(hr)) { SetDxgiErr(L"CreateSampler", hr); return false; }

        D3D11_BUFFER_DESC bd{};
        bd.ByteWidth = sizeof(ShaderCB);
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        hr = m_device->CreateBuffer(&bd, nullptr, &m_cb);
        if (FAILED(hr)) { SetDxgiErr(L"CreateCB", hr); return false; }
        return true;
    }

    bool CreateRenderTarget() {
        m_rtv.Reset();
        ComPtr<ID3D11Texture2D> back;
        if (FAILED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&back)))) return false;
        return SUCCEEDED(m_device->CreateRenderTargetView(back.Get(), nullptr, &m_rtv));
    }

    bool InitDXGI(const CaptureParams& p, int initW, int initH) {
        ReleaseDXGI();

        ComPtr<IDXGIFactory1> factory;
        HRESULT hrF = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
        if (FAILED(hrF)) { SetDxgiErr(L"CreateDXGIFactory1", hrF); return false; }

        ComPtr<IDXGIAdapter1> chosenAdapter;
        ComPtr<IDXGIOutput>   chosenOutput;
        DXGI_OUTPUT_DESC      chosenDesc{};

        for (UINT ai = 0; ; ++ai) {
            ComPtr<IDXGIAdapter1> adapter;
            if (factory->EnumAdapters1(ai, &adapter) == DXGI_ERROR_NOT_FOUND) break;
            for (UINT oi = 0; ; ++oi) {
                ComPtr<IDXGIOutput> output;
                if (adapter->EnumOutputs(oi, &output) == DXGI_ERROR_NOT_FOUND) break;
                DXGI_OUTPUT_DESC od{};
                if (SUCCEEDED(output->GetDesc(&od))) {
                    bool matchName = _wcsicmp(od.DeviceName, p.sourceDevice.c_str()) == 0;
                    bool matchHandle = (p.sourceMonitor != nullptr && od.Monitor == p.sourceMonitor);
                    if (matchName || matchHandle) {
                        chosenAdapter = adapter;
                        chosenOutput  = output;
                        chosenDesc    = od;
                        break;
                    }
                }
            }
            if (chosenOutput) break;
        }

        if (!chosenOutput || !chosenAdapter) { SetDxgiErr(L"OutputNotFound", E_FAIL); return false; }

        D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
        D3D_FEATURE_LEVEL gotLevel{};
        HRESULT hr = D3D11CreateDevice(chosenAdapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                                       D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 3,
                                       D3D11_SDK_VERSION, &m_device, &gotLevel, &m_ctx);
        if (FAILED(hr)) { SetDxgiErr(L"D3D11CreateDevice", hr); return false; }

        ComPtr<IDXGIOutput1> output1;
        hr = chosenOutput.As(&output1);
        if (FAILED(hr)) { SetDxgiErr(L"QI IDXGIOutput1", hr); return false; }

        hr = output1->DuplicateOutput(m_device.Get(), &m_dupl);
        if (FAILED(hr)) { SetDxgiErr(L"DuplicateOutput", hr); return false; }

        DXGI_OUTDUPL_DESC dd{};
        m_dupl->GetDesc(&dd);
        m_rotation = (dd.Rotation >= DXGI_MODE_ROTATION_IDENTITY && dd.Rotation <= DXGI_MODE_ROTATION_ROTATE270)
                         ? ((int)dd.Rotation - 1)
                         : 0;
        m_desktopCoords = chosenDesc.DesktopCoordinates;
        m_srcW = chosenDesc.DesktopCoordinates.right - chosenDesc.DesktopCoordinates.left;
        m_srcH = chosenDesc.DesktopCoordinates.bottom - chosenDesc.DesktopCoordinates.top;

        // Create BitBlt-model swap chain (DXGI_SWAP_EFFECT_DISCARD) via device's factory
        // so WS_EX_LAYERED + WS_EX_TRANSPARENT click-through and LWA_ALPHA work reliably on Win10/11.
        ComPtr<IDXGIDevice1> dxgiDev;
        if (SUCCEEDED(m_device.As(&dxgiDev))) {
            dxgiDev->SetMaximumFrameLatency(1);
        }
        ComPtr<IDXGIFactory1> devFactory;
        if (FAILED(chosenAdapter->GetParent(IID_PPV_ARGS(&devFactory)))) {
            devFactory = factory;
        }

        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount       = 1;
        sd.BufferDesc.Width  = (UINT)(initW > 16 ? initW : 320);
        sd.BufferDesc.Height = (UINT)(initH > 16 ? initH : 180);
        sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow      = m_hwnd;
        sd.SampleDesc        = { 1, 0 };
        sd.Windowed          = TRUE;
        sd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;
        sd.Flags             = 0;
        hr = devFactory->CreateSwapChain(m_device.Get(), &sd, &m_swapChain);
        if (FAILED(hr)) { SetDxgiErr(L"CreateSwapChain", hr); return false; }
        devFactory->MakeWindowAssociation(m_hwnd, DXGI_MWA_NO_ALT_ENTER);

        m_swapW = sd.BufferDesc.Width;
        m_swapH = sd.BufferDesc.Height;

        if (!CreateRenderTarget()) { SetDxgiErr(L"CreateRenderTarget", E_FAIL); return false; }
        if (!CompileShaders()) return false;

        m_hasFrame = false;
        SetDxgiErr(L"OK", S_OK);
        return true;
    }

    void ResizeSwapChain(int w, int h) {
        if (!m_swapChain || !m_device || !m_ctx) return;
        UINT nw = (UINT)(w > 16 ? w : 16);
        UINT nh = (UINT)(h > 16 ? h : 16);
        if (nw == m_swapW && nh == m_swapH) return;
        m_ctx->OMSetRenderTargets(0, nullptr, nullptr);
        m_rtv.Reset();
        HRESULT hr = m_swapChain->ResizeBuffers(0, nw, nh, DXGI_FORMAT_UNKNOWN, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
            SetDxgiErr(L"ResizeBuffers", hr);
            ReleaseDXGI();
            return;
        }
        if (SUCCEEDED(hr)) {
            m_swapW = nw;
            m_swapH = nh;
            CreateRenderTarget();
        }
    }

    bool UpdateCachedTexture(ID3D11Texture2D* frameTex) {
        D3D11_TEXTURE2D_DESC td{};
        frameTex->GetDesc(&td);
        if (!m_cachedTex || td.Width != m_texW || td.Height != m_texH) {
            m_cachedSrv.Reset();
            m_cachedTex.Reset();
            D3D11_TEXTURE2D_DESC cd{};
            cd.Width = td.Width;
            cd.Height = td.Height;
            cd.MipLevels = 1;
            cd.ArraySize = 1;
            cd.Format = td.Format;
            cd.SampleDesc = { 1, 0 };
            cd.Usage = D3D11_USAGE_DEFAULT;
            cd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(m_device->CreateTexture2D(&cd, nullptr, &m_cachedTex))) return false;
            if (FAILED(m_device->CreateShaderResourceView(m_cachedTex.Get(), nullptr, &m_cachedSrv))) return false;
            m_texW = td.Width;
            m_texH = td.Height;
        }
        m_ctx->CopyResource(m_cachedTex.Get(), frameTex);
        m_hasFrame = true;
        return true;
    }

    bool RenderDXGI(bool showCursor) {
        if (!m_hasFrame || !m_rtv || !m_cachedSrv || !m_swapChain) return true;

        // Compute normalized cursor UV from live global cursor position (works seamlessly across monitors & updates smoothly even when desktop doesn't repaint!)
        float curU = -1.0f, curV = -1.0f;
        if (showCursor) {
            POINT pt{};
            if (GetCursorPos(&pt)) {
                int dw = m_desktopCoords.right - m_desktopCoords.left;
                int dh = m_desktopCoords.bottom - m_desktopCoords.top;
                if (dw > 0 && dh > 0 &&
                    pt.x >= m_desktopCoords.left && pt.x < m_desktopCoords.right &&
                    pt.y >= m_desktopCoords.top  && pt.y < m_desktopCoords.bottom) {
                    curU = (float)(pt.x - m_desktopCoords.left) / (float)dw;
                    curV = (float)(pt.y - m_desktopCoords.top)  / (float)dh;
                }
            }
        }

        ShaderCB cb{};
        cb.texSize[0] = (float)m_texW;
        cb.texSize[1] = (float)m_texH;
        cb.viewSize[0] = (float)m_swapW;
        cb.viewSize[1] = (float)m_swapH;
        cb.cursorUv[0] = curU;
        cb.cursorUv[1] = curV;
        cb.rotation = m_rotation;
        cb.showCursor = showCursor ? 1 : 0;
        m_ctx->UpdateSubresource(m_cb.Get(), 0, nullptr, &cb, 0, 0);

        D3D11_VIEWPORT vp{};
        vp.Width = (float)m_swapW;
        vp.Height = (float)m_swapH;
        vp.MaxDepth = 1.0f;
        m_ctx->RSSetViewports(1, &vp);

        ID3D11RenderTargetView* rtv = m_rtv.Get();
        m_ctx->OMSetRenderTargets(1, &rtv, nullptr);
        m_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_ctx->IASetInputLayout(nullptr);
        m_ctx->VSSetShader(m_vs.Get(), nullptr, 0);
        m_ctx->PSSetShader(m_ps.Get(), nullptr, 0);

        ID3D11Buffer* cbs[] = { m_cb.Get() };
        m_ctx->PSSetConstantBuffers(0, 1, cbs);
        ID3D11ShaderResourceView* srvs[] = { m_cachedSrv.Get() };
        m_ctx->PSSetShaderResources(0, 1, srvs);
        ID3D11SamplerState* smps[] = { m_sampler.Get() };
        m_ctx->PSSetSamplers(0, 1, smps);

        m_ctx->Draw(3, 0);

        ID3D11ShaderResourceView* nullSrv = nullptr;
        m_ctx->PSSetShaderResources(0, 1, &nullSrv);

        HRESULT hr = m_swapChain->Present(0, 0);
        if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) {
            SetDxgiErr(L"Present", hr);
            return false;
        }
        return true;
    }

    bool RenderGDI(const RECT& srcBounds, int dstW, int dstH, bool showCursor) {
        int sw = srcBounds.right - srcBounds.left;
        int sh = srcBounds.bottom - srcBounds.top;
        if (sw <= 0 || sh <= 0 || dstW <= 0 || dstH <= 0) return false;
        m_srcW = sw;
        m_srcH = sh;

        if (!m_memDC || m_dibW != dstW || m_dibH != dstH) {
            ReleaseGDI();
            HDC scr = GetDC(nullptr);
            m_memDC = CreateCompatibleDC(scr);
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = dstW;
            bmi.bmiHeader.biHeight = -dstH;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            m_dib = CreateDIBSection(scr, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
            ReleaseDC(nullptr, scr);
            if (!m_dib || !m_memDC) { ReleaseGDI(); return false; }
            SelectObject(m_memDC, m_dib);
            m_dibW = dstW;
            m_dibH = dstH;
        }

        HDC scrDC = GetDC(nullptr);
        if (!scrDC) return false;
        SetStretchBltMode(m_memDC, HALFTONE);
        SetBrushOrgEx(m_memDC, 0, 0, nullptr);
        BOOL ok = StretchBlt(m_memDC, 0, 0, dstW, dstH,
                             scrDC, srcBounds.left, srcBounds.top, sw, sh,
                             SRCCOPY | CAPTUREBLT);
        ReleaseDC(nullptr, scrDC);
        if (!ok) return false;

        if (showCursor) {
            CURSORINFO ci{};
            ci.cbSize = sizeof(ci);
            if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) {
                int cx = ci.ptScreenPos.x;
                int cy = ci.ptScreenPos.y;
                if (cx >= srcBounds.left && cx < srcBounds.right &&
                    cy >= srcBounds.top  && cy < srcBounds.bottom) {
                    int dx = (int)((double)(cx - srcBounds.left) * dstW / sw);
                    int dy = (int)((double)(cy - srcBounds.top)  * dstH / sh);
                    int hotX = 0, hotY = 0;
                    ICONINFO ii{};
                    if (GetIconInfo(ci.hCursor, &ii)) {
                        int bw = 32, bh = 32;
                        BITMAP bm{};
                        HBITMAP hBmp = ii.hbmColor ? ii.hbmColor : ii.hbmMask;
                        if (hBmp && GetObjectW(hBmp, sizeof(bm), &bm)) {
                            if (bm.bmWidth > 0) bw = bm.bmWidth;
                            if (bm.bmHeight > 0) {
                                bh = ii.hbmColor ? bm.bmHeight : (bm.bmHeight / 2);
                                if (bh <= 0) bh = bm.bmHeight;
                            }
                        }
                        hotX = (int)((double)ii.xHotspot * 12.0 / (double)bw);
                        hotY = (int)((double)ii.yHotspot * 12.0 / (double)bh);
                        if (ii.hbmMask)  DeleteObject(ii.hbmMask);
                        if (ii.hbmColor) DeleteObject(ii.hbmColor);
                    }
                    DrawIconEx(m_memDC, dx - hotX, dy - hotY, ci.hCursor, 12, 12, 0, nullptr, DI_NORMAL);
                }
            }
        }

        // Subtle 1px border
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(82, 94, 118));
        HGDIOBJ oldPen = SelectObject(m_memDC, pen);
        HGDIOBJ oldBr  = SelectObject(m_memDC, GetStockObject(NULL_BRUSH));
        Rectangle(m_memDC, 0, 0, dstW, dstH);
        SelectObject(m_memDC, oldBr);
        SelectObject(m_memDC, oldPen);
        DeleteObject(pen);

        HDC winDC = GetDC(m_hwnd);
        if (winDC) {
            BitBlt(winDC, 0, 0, dstW, dstH, m_memDC, 0, 0, SRCCOPY);
            ReleaseDC(m_hwnd, winDC);
        }
        return true;
    }

    void ThreadMain() {
        HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        bool useDXGI = true;
        ULONGLONG dxgiRetryAt = 0;

        while (m_running.load()) {
            CaptureParams p;
            int w, h;
            bool needReinit, needResize, needRedraw;
            {
                std::lock_guard<std::mutex> lk(m_mutex);
                p = m_params;
                w = m_pendingW;
                h = m_pendingH;
                needReinit = m_reinitDirty;
                needResize = m_resizeDirty;
                needRedraw = m_redrawDirty;
                m_reinitDirty = false;
                m_resizeDirty = false;
                m_redrawDirty = false;
            }

            DWORD frameIntervalMs = (DWORD)(1000 / (p.fps > 0 ? p.fps : 30));
            ULONGLONG startTick = GetTickCount64();

            if (needReinit) {
                ReleaseDXGI();
                useDXGI = true;
                dxgiRetryAt = 0;
            }

            // Try DXGI Desktop Duplication first (retry periodically on transient errors like UAC/session switch)
            if (useDXGI && !m_dupl && startTick >= dxgiRetryAt) {
                if (InitDXGI(p, w, h)) {
                    m_backend = CaptureBackend::DXGI;
                } else {
                    HRESULT errHr;
                    {
                        std::lock_guard<std::mutex> lk(m_mutex);
                        errHr = m_lastDxgiHr;
                    }
                    ReleaseDXGI();
                    if (errHr == E_ACCESSDENIED || errHr == DXGI_ERROR_SESSION_DISCONNECTED ||
                        errHr == DXGI_ERROR_NOT_CURRENTLY_AVAILABLE) {
                        dxgiRetryAt = startTick + 5000;
                    } else {
                        useDXGI = false;
                    }
                }
            }

            if (useDXGI && m_dupl) {
                if (needResize) ResizeSwapChain(w, h);
                if (!m_dupl) {
                    dxgiRetryAt = GetTickCount64() + 400;
                    m_backend = CaptureBackend::Idle;
                    WaitForSingleObject(m_stopEvent, 350);
                    continue;
                }

                DXGI_OUTDUPL_FRAME_INFO fi{};
                ComPtr<IDXGIResource> res;
                HRESULT hr = m_dupl->AcquireNextFrame(16, &fi, &res);

                if (hr == S_OK) {
                    if (!m_hasFrame || fi.LastPresentTime.QuadPart != 0) {
                        ComPtr<ID3D11Texture2D> frameTex;
                        if (SUCCEEDED(res.As(&frameTex))) {
                            UpdateCachedTexture(frameTex.Get());
                        }
                    }
                    m_dupl->ReleaseFrame();
                    POINT pt{};
                    GetCursorPos(&pt);
                    m_lastCursorScreenX = pt.x;
                    m_lastCursorScreenY = pt.y;
                    if (!RenderDXGI(p.showCursor)) {
                        ReleaseDXGI();
                        dxgiRetryAt = GetTickCount64() + 400;
                        m_backend = CaptureBackend::Idle;
                        WaitForSingleObject(m_stopEvent, 350);
                        continue;
                    }
                } else if (hr == DXGI_ERROR_WAIT_TIMEOUT) {
                    bool cursorMoved = false;
                    if (p.showCursor) {
                        POINT pt{};
                        if (GetCursorPos(&pt)) {
                            bool inNow = (pt.x >= m_desktopCoords.left && pt.x < m_desktopCoords.right &&
                                          pt.y >= m_desktopCoords.top  && pt.y < m_desktopCoords.bottom);
                            bool inPrev = (m_lastCursorScreenX >= m_desktopCoords.left && m_lastCursorScreenX < m_desktopCoords.right &&
                                           m_lastCursorScreenY >= m_desktopCoords.top  && m_lastCursorScreenY < m_desktopCoords.bottom);
                            if ((inNow || inPrev) && (pt.x != m_lastCursorScreenX || pt.y != m_lastCursorScreenY)) {
                                cursorMoved = true;
                                m_lastCursorScreenX = pt.x;
                                m_lastCursorScreenY = pt.y;
                            }
                        }
                    }
                    if (needRedraw || needResize || cursorMoved) {
                        if (!RenderDXGI(p.showCursor)) {
                            ReleaseDXGI();
                            dxgiRetryAt = GetTickCount64() + 400;
                            m_backend = CaptureBackend::Idle;
                            WaitForSingleObject(m_stopEvent, 350);
                            continue;
                        }
                    }
                } else if (hr == DXGI_ERROR_ACCESS_LOST || hr == DXGI_ERROR_INVALID_CALL) {
                    // Mode switch, UAC prompt, lock screen, fullscreen transition
                    ReleaseDXGI();
                    dxgiRetryAt = GetTickCount64() + 400;
                    m_backend = CaptureBackend::Idle;
                    WaitForSingleObject(m_stopEvent, 350);
                    continue;
                } else {
                    SetDxgiErr(L"AcquireNextFrame", hr);
                    ReleaseDXGI();
                    useDXGI = false;
                }
            } else {
                // Bulletproof GDI fallback
                if (RenderGDI(p.sourceBounds, w, h, p.showCursor)) {
                    m_backend = CaptureBackend::GDI;
                } else {
                    m_backend = CaptureBackend::Error;
                }
            }

            ULONGLONG elapsed = GetTickCount64() - startTick;
            DWORD waitMs = (elapsed < frameIntervalMs) ? (DWORD)(frameIntervalMs - elapsed) : 1;
            if (WaitForSingleObject(m_stopEvent, waitMs) == WAIT_OBJECT_0) break;
        }

        ReleaseDXGI();
        ReleaseGDI();
        if (SUCCEEDED(comHr)) CoUninitialize();
    }
};
