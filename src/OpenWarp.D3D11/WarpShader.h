#pragma once

// WarpShader - HLSL Fullscreen Triangle Vertex/Pixel Shader für 2D Bild-Verschiebung
// Kompiliert zur Laufzeit via D3DCompile, keine Offline-Kompilierung nötig

#include <d3d11.h>
#include <wrl/client.h>
#include "OpenWarpShared.h"

namespace OpenWarp::D3D11 {

using Microsoft::WRL::ComPtr;

// -----------------------------------------------------------------------------
// Constant Buffer für Shader (muss mit HLSL cbuffer layout matchen)
// -----------------------------------------------------------------------------
struct alignas(16) WarpConstants {
    float ShiftX;           // UV-Shift X (-1.0 bis +1.0)
    float ShiftY;           // UV-Shift Y (-1.0 bis +1.0)
    uint32_t EdgeMode;      // 0=Clamp, 1=Mirror, 2=FadeToBlack
    float Pad;              // Padding für 16-Byte Alignment
};
static_assert(sizeof(WarpConstants) == 16, "WarpConstants must be 16 bytes aligned");

// -----------------------------------------------------------------------------
// WarpShader Klasse - verwaltet Shader, Input Layout, Constant Buffer, Sampler
// -----------------------------------------------------------------------------
class WarpShader {
public:
    WarpShader() noexcept = default;
    ~WarpShader() = default;

    WarpShader(const WarpShader&) = delete;
    WarpShader& operator=(const WarpShader&) = delete;
    WarpShader(WarpShader&&) = delete;
    WarpShader& operator=(WarpShader&&) = delete;

    // Initialisierung: Shader kompilieren, Resources erstellen
    HRESULT Initialize(ID3D11Device* pDevice) noexcept;

    // Cleanup
    void Shutdown() noexcept;

    // Warp-Draw ausführen: Source Texture -> Render Target (Backbuffer)
    // pSrcSRV: Shader Resource View der Quelle (Backbuffer Copy oder Original)
    // pRTV: Render Target View des Ziels (Backbuffer)
    // shiftX, shiftY: Pixel-Shift (werden intern zu UV konvertiert)
    // width, height: Backbuffer Dimensionen
    // edgeMode: Randbehandlung
    void Execute(
        ID3D11DeviceContext* pContext,
        ID3D11ShaderResourceView* pSrcSRV,
        ID3D11RenderTargetView* pRTV,
        int32_t shiftX,
        int32_t shiftY,
        uint32_t width,
        uint32_t height,
        OpenWarp::EdgeMode edgeMode
    ) noexcept;

    // Prüfen ob bereit
    bool IsReady() const noexcept { return m_Ready; }

private:
    // Shader Bytecode als String-Literale (embedded HLSL)
    static constexpr const char* VS_SOURCE = R"hlsl(
cbuffer WarpCB : register(b0) {
    float ShiftX;
    float ShiftY;
    uint EdgeMode;
    float Pad;
};

struct VS_IN {
    uint VertexID : SV_VertexID;
};

struct VS_OUT {
    float4 Pos : SV_Position;
    float2 UV  : TEXCOORD0;
};

VS_OUT main(VS_IN input) {
    VS_OUT output;
    // Fullscreen Triangle: 3 Vertices covering entire screen
    // VertexID: 0 -> (-1,  3), 1 -> (3, -1), 2 -> (-1, -1)
    float2 pos[3] = {
        float2(-1.0f,  3.0f),
        float2( 3.0f, -1.0f),
        float2(-1.0f, -1.0f)
    };
    float2 uv[3] = {
        float2(0.0f, 2.0f),
        float2(2.0f, 0.0f),
        float2(0.0f, 0.0f)
    };
    output.Pos = float4(pos[input.VertexID], 0.0f, 1.0f);
    output.UV  = uv[input.VertexID];
    return output;
}
)hlsl";

    static constexpr const char* PS_SOURCE = R"hlsl(
cbuffer WarpCB : register(b0) {
    float ShiftX;
    float ShiftY;
    uint EdgeMode;
    float Pad;
};

Texture2D<float4> g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

struct PS_IN {
    float4 Pos : SV_Position;
    float2 UV  : TEXCOORD0;
};

float4 main(PS_IN input) : SV_Target {
    float2 uv = input.UV + float2(ShiftX, ShiftY);

    // Edge Mode Handling
    if (EdgeMode == 1u) { // Mirror
        uv = frac(uv * 0.5f) * 2.0f;
        uv = lerp(uv, 2.0f - uv, floor(uv));
    }
    else if (EdgeMode == 2u) { // FadeToBlack
        if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f) {
            return float4(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
    // EdgeMode 0 = Clamp (Default Sampler Verhaltens)

    return g_Texture.Sample(g_Sampler, uv);
}
)hlsl";

    // Resources
    ComPtr<ID3D11VertexShader> m_VertexShader;
    ComPtr<ID3D11PixelShader> m_PixelShader;
    ComPtr<ID3D11Buffer> m_ConstantBuffer;
    ComPtr<ID3D11SamplerState> m_SamplerClamp;
    ComPtr<ID3D11SamplerState> m_SamplerMirror;
    ComPtr<ID3D11RasterizerState> m_RasterizerState;
    ComPtr<ID3D11BlendState> m_BlendState;
    ComPtr<ID3D11DepthStencilState> m_DepthStencilState;

    bool m_Ready = false;

    // Helper: Shader kompilieren
    HRESULT CompileShader(
        const char* source,
        const char* entryPoint,
        const char* target,
        ID3DBlob** ppBlob
    ) const noexcept;
};

} // namespace OpenWarp::D3D11