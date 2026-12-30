// WarpShader.cpp - Implementation

#include "WarpShader.h"
#include <d3dcompiler.h>
#include <cassert>

namespace OpenWarp::D3D11 {

HRESULT WarpShader::CompileShader(
    const char* source,
    const char* entryPoint,
    const char* target,
    ID3DBlob** ppBlob
) const noexcept {
    ComPtr<ID3DBlob> errorBlob;
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
    flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
#endif

    HRESULT hr = D3DCompile(
        source,
        strlen(source),
        nullptr,
        nullptr,
        nullptr,
        entryPoint,
        target,
        flags,
        0,
        ppBlob,
        errorBlob.GetAddressOf()
    );

    if (FAILED(hr) && errorBlob) {
        // In Produktion: Loggen via OutputDebugString oder Shared Memory
        OutputDebugStringA("OpenWarp Shader Compile Error: ");
        OutputDebugStringA(static_cast<const char*>(errorBlob->GetBufferPointer()));
        OutputDebugStringA("\n");
    }

    return hr;
}

HRESULT WarpShader::Initialize(ID3D11Device* pDevice) noexcept {
    if (m_Ready) return S_OK;
    if (!pDevice) return E_INVALIDARG;

    HRESULT hr = S_OK;
    ComPtr<ID3DBlob> vsBlob, psBlob;

    // Vertex Shader kompilieren
    hr = CompileShader(VS_SOURCE, "main", "vs_5_0", vsBlob.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = pDevice->CreateVertexShader(
        vsBlob->GetBufferPointer(),
        vsBlob->GetBufferSize(),
        nullptr,
        m_VertexShader.GetAddressOf()
    );
    if (FAILED(hr)) return hr;

    // Pixel Shader kompilieren
    hr = CompileShader(PS_SOURCE, "main", "ps_5_0", psBlob.GetAddressOf());
    if (FAILED(hr)) return hr;

    hr = pDevice->CreatePixelShader(
        psBlob->GetBufferPointer(),
        psBlob->GetBufferSize(),
        nullptr,
        m_PixelShader.GetAddressOf()
    );
    if (FAILED(hr)) return hr;

    // Constant Buffer (16 Byte aligned)
    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(WarpConstants);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    cbDesc.MiscFlags = 0;
    cbDesc.StructureByteStride = 0;

    hr = pDevice->CreateBuffer(&cbDesc, nullptr, m_ConstantBuffer.GetAddressOf());
    if (FAILED(hr)) return hr;

    // Sampler States
    // Clamp Sampler (Default)
    D3D11_SAMPLER_DESC sampDesc{};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampDesc.MinLOD = 0;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = pDevice->CreateSamplerState(&sampDesc, m_SamplerClamp.GetAddressOf());
    if (FAILED(hr)) return hr;

    // Mirror Sampler
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_MIRROR;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_MIRROR;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_MIRROR;

    hr = pDevice->CreateSamplerState(&sampDesc, m_SamplerMirror.GetAddressOf());
    if (FAILED(hr)) return hr;

    // Rasterizer State (kein Culling, Scissor aus)
    D3D11_RASTERIZER_DESC rsDesc{};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_NONE;
    rsDesc.FrontCounterClockwise = FALSE;
    rsDesc.DepthBias = 0;
    rsDesc.DepthBiasClamp = 0.0f;
    rsDesc.SlopeScaledDepthBias = 0.0f;
    rsDesc.DepthClipEnable = FALSE;
    rsDesc.ScissorEnable = FALSE;
    rsDesc.MultisampleEnable = FALSE;
    rsDesc.AntialiasedLineEnable = FALSE;

    hr = pDevice->CreateRasterizerState(&rsDesc, m_RasterizerState.GetAddressOf());
    if (FAILED(hr)) return hr;

    // Blend State (kein Blending - opaque copy)
    D3D11_BLEND_DESC blendDesc{};
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = FALSE;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    hr = pDevice->CreateBlendState(&blendDesc, m_BlendState.GetAddressOf());
    if (FAILED(hr)) return hr;

    // Depth Stencil State (Depth Test aus)
    D3D11_DEPTH_STENCIL_DESC dsDesc{};
    dsDesc.DepthEnable = FALSE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
    dsDesc.StencilEnable = FALSE;

    hr = pDevice->CreateDepthStencilState(&dsDesc, m_DepthStencilState.GetAddressOf());
    if (FAILED(hr)) return hr;

    m_Ready = true;
    return S_OK;
}

void WarpShader::Shutdown() noexcept {
    m_VertexShader.Reset();
    m_PixelShader.Reset();
    m_ConstantBuffer.Reset();
    m_SamplerClamp.Reset();
    m_SamplerMirror.Reset();
    m_RasterizerState.Reset();
    m_BlendState.Reset();
    m_DepthStencilState.Reset();
    m_Ready = false;
}

void WarpShader::Execute(
    ID3D11DeviceContext* pContext,
    ID3D11ShaderResourceView* pSrcSRV,
    ID3D11RenderTargetView* pRTV,
    int32_t shiftX,
    int32_t shiftY,
    uint32_t width,
    uint32_t height,
    OpenWarp::EdgeMode edgeMode
) noexcept {
    if (!m_Ready || !pContext || !pSrcSRV || !pRTV) return;
    if (width == 0 || height == 0) return;

    // Constants berechnen: Pixel -> UV (0.0 - 1.0)
    WarpConstants constants{};
    constants.ShiftX = static_cast<float>(shiftX) / static_cast<float>(width);
    constants.ShiftY = static_cast<float>(shiftY) / static_cast<float>(height);
    constants.EdgeMode = static_cast<uint32_t>(edgeMode);
    constants.Pad = 0.0f;

    // Constant Buffer updaten
    D3D11_MAPPED_SUBRESOURCE mapped{};
    HRESULT hr = pContext->Map(m_ConstantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (SUCCEEDED(hr)) {
        memcpy(mapped.pData, &constants, sizeof(constants));
        pContext->Unmap(m_ConstantBuffer.Get(), 0);
    } else {
        return; // Mapping fehlgeschlagen
    }

    // State setzen
    pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pContext->IASetInputLayout(nullptr); // Kein Vertex Buffer, VertexID im Shader

    pContext->VSSetShader(m_VertexShader.Get(), nullptr, 0);
    pContext->VSSetConstantBuffers(0, 1, m_ConstantBuffer.GetAddressOf());

    pContext->PSSetShader(m_PixelShader.Get(), nullptr, 0);
    pContext->PSSetConstantBuffers(0, 1, m_ConstantBuffer.GetAddressOf());
    pContext->PSSetShaderResources(0, 1, &pSrcSRV);

    // Sampler basierend auf EdgeMode wählen
    ID3D11SamplerState* samplers[1] = { 
        (edgeMode == OpenWarp::EdgeMode::Mirror) ? m_SamplerMirror.Get() : m_SamplerClamp.Get() 
    };
    pContext->PSSetSamplers(0, 1, samplers);

    pContext->RSSetState(m_RasterizerState.Get());
    pContext->OMSetBlendState(m_BlendState.Get(), nullptr, 0xFFFFFFFF);
    pContext->OMSetDepthStencilState(m_DepthStencilState.Get(), 0);
    pContext->OMSetRenderTargets(1, &pRTV, nullptr);

    // Viewport setzen (fullscreen)
    D3D11_VIEWPORT vp{};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(width);
    vp.Height = static_cast<float>(height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    pContext->RSSetViewports(1, &vp);

    // Draw: 3 Vertices (Fullscreen Triangle)
    pContext->Draw(3, 0);

    // Cleanup: Resources unbinden (wichtig für korrektes Rendering des Spiels danach)
    ID3D11ShaderResourceView* nullSRV = nullptr;
    pContext->PSSetShaderResources(0, 1, &nullSRV);
    pContext->VSSetShader(nullptr, nullptr, 0);
    pContext->PSSetShader(nullptr, nullptr, 0);
}

} // namespace OpenWarp::D3D11