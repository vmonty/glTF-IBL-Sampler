#pragma once
#include "ResultType.h"
#include <cstdint>
#include <vector>

namespace IBLLib
{

// DDS File Header structures
#pragma pack(push, 1)

struct DDS_PIXELFORMAT {
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwFourCC;
    uint32_t dwRGBBitCount;
    uint32_t dwRBitMask;
    uint32_t dwGBitMask;
    uint32_t dwBBitMask;
    uint32_t dwABitMask;
};

struct DDS_HEADER {
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwHeight;
    uint32_t dwWidth;
    uint32_t dwPitchOrLinearSize;
    uint32_t dwDepth;
    uint32_t dwMipMapCount;
    uint32_t dwReserved1[11];
    DDS_PIXELFORMAT ddspf;
    uint32_t dwCaps;
    uint32_t dwCaps2;
    uint32_t dwCaps3;
    uint32_t dwCaps4;
    uint32_t dwReserved2;
};

struct DDS_HEADER_DXT10 {
    uint32_t dxgiFormat;
    uint32_t resourceDimension;
    uint32_t miscFlag;
    uint32_t arraySize;
    uint32_t miscFlags2;
};

#pragma pack(pop)

// DDS Flags
#define DDSD_CAPS 0x1
#define DDSD_HEIGHT 0x2
#define DDSD_WIDTH 0x4
#define DDSD_PITCH 0x8
#define DDSD_PIXELFORMAT 0x1000
#define DDSD_MIPMAPCOUNT 0x20000
#define DDSD_LINEARSIZE 0x80000
#define DDSD_DEPTH 0x800000

#define DDPF_ALPHAPIXELS 0x1
#define DDPF_FOURCC 0x4
#define DDPF_RGB 0x40

#define DDSCAPS_COMPLEX 0x8
#define DDSCAPS_MIPMAP 0x400000
#define DDSCAPS_TEXTURE 0x1000

#define DDSCAPS2_CUBEMAP 0x200
#define DDSCAPS2_CUBEMAP_POSITIVEX 0x400
#define DDSCAPS2_CUBEMAP_NEGATIVEX 0x800
#define DDSCAPS2_CUBEMAP_POSITIVEY 0x1000
#define DDSCAPS2_CUBEMAP_NEGATIVEY 0x2000
#define DDSCAPS2_CUBEMAP_POSITIVEZ 0x4000
#define DDSCAPS2_CUBEMAP_NEGATIVEZ 0x8000

// DXGI Format enums (correct values)
enum DXGI_FORMAT {
    DXGI_FORMAT_UNKNOWN = 0,
    DXGI_FORMAT_R32G32B32A32_FLOAT = 2,
    DXGI_FORMAT_R16G16B16A16_FLOAT = 10,
    DXGI_FORMAT_R8G8B8A8_UNORM = 28,
};

class DDSImage {
public:
    DDSImage();
    DDSImage(uint32_t width, uint32_t height, DXGI_FORMAT format, uint32_t mipLevels, bool isCubeMap);
    ~DDSImage();

    Result writeFace(const std::vector<uint8_t>& data, uint32_t faceIndex, uint32_t mipLevel);
    Result writeFace(const uint8_t* data, uint32_t dataSize, uint32_t faceIndex, uint32_t mipLevel);
    Result save(const char* filepath);

    uint32_t getWidth() const { return m_width; }
    uint32_t getHeight() const { return m_height; }
    uint32_t getMipLevels() const { return m_mipLevels; }
    DXGI_FORMAT getFormat() const { return m_format; }

private:
    uint32_t m_width;
    uint32_t m_height;
    DXGI_FORMAT m_format;
    uint32_t m_mipLevels;
    bool m_isCubeMap;
    uint32_t m_bytesPerPixel;

    std::vector<std::vector<uint8_t>> m_faceData;

    uint32_t calculateFaceSize(uint32_t mipLevel) const;
    uint32_t getFormatByteSize() const;
    DXGI_FORMAT getFormatFromVkFormat(uint32_t vkFormat);
};

} // !IBLLib
