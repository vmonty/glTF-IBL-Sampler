#include "DDSImage.h"
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace IBLLib
{

DDSImage::DDSImage()
    : m_width(0), m_height(0), m_format(DXGI_FORMAT_UNKNOWN), m_mipLevels(0), m_isCubeMap(false), m_bytesPerPixel(0)
{
}

DDSImage::DDSImage(uint32_t width, uint32_t height, DXGI_FORMAT format, uint32_t mipLevels, bool isCubeMap)
    : m_width(width), m_height(height), m_format(format), m_mipLevels(mipLevels), m_isCubeMap(isCubeMap), m_bytesPerPixel(0)
{
    // Get format byte size first
    m_bytesPerPixel = getFormatByteSize();
    
    // Allocate storage for all faces and mip levels
    uint32_t numFaces = isCubeMap ? 6 : 1;
    m_faceData.resize(numFaces);
    
    for (uint32_t face = 0; face < numFaces; ++face)
    {
        m_faceData[face].clear();
        uint32_t currentWidth = m_width;
        uint32_t currentHeight = m_height;
        
        // Allocate space for all mip levels of this face
        for (uint32_t mip = 0; mip < m_mipLevels; ++mip)
        {
            uint32_t mipSize = currentWidth * currentHeight * m_bytesPerPixel;
            size_t currentOffset = m_faceData[face].size();
            m_faceData[face].resize(currentOffset + mipSize);
            
            currentWidth = std::max(1U, currentWidth >> 1);
            currentHeight = std::max(1U, currentHeight >> 1);
        }
    }
}

DDSImage::~DDSImage()
{
    m_faceData.clear();
}

uint32_t DDSImage::getFormatByteSize() const
{
    switch (m_format)
    {
        case DXGI_FORMAT_R32G32B32A32_FLOAT: return 16;
        case DXGI_FORMAT_R16G16B16A16_FLOAT: return 8;
        case DXGI_FORMAT_R8G8B8A8_UNORM: return 4;
        default: return 4;
    }
}

uint32_t DDSImage::calculateFaceSize(uint32_t mipLevel) const
{
    uint32_t currentWidth = m_width;
    uint32_t currentHeight = m_height;
    
    for (uint32_t i = 0; i < mipLevel; ++i)
    {
        currentWidth = std::max(1U, currentWidth >> 1);
        currentHeight = std::max(1U, currentHeight >> 1);
    }
    
    return currentWidth * currentHeight * m_bytesPerPixel;
}

Result DDSImage::writeFace(const std::vector<uint8_t>& data, uint32_t faceIndex, uint32_t mipLevel)
{
    return writeFace(data.data(), static_cast<uint32_t>(data.size()), faceIndex, mipLevel);
}

Result DDSImage::writeFace(const uint8_t* data, uint32_t dataSize, uint32_t faceIndex, uint32_t mipLevel)
{
    if (faceIndex >= m_faceData.size() || mipLevel >= m_mipLevels)
    {
        return Result::InvalidArgument;
    }
    
    if (data == nullptr || dataSize == 0)
    {
        return Result::InvalidArgument;
    }
    
    uint32_t expectedSize = calculateFaceSize(mipLevel);
    if (dataSize < expectedSize)
    {
        return Result::InvalidArgument;
    }
    
    // Calculate offset for this mip level within the face data
    size_t offset = 0;
    uint32_t currentWidth = m_width;
    uint32_t currentHeight = m_height;
    
    for (uint32_t mip = 0; mip < mipLevel; ++mip)
    {
        offset += currentWidth * currentHeight * m_bytesPerPixel;
        currentWidth = std::max(1U, currentWidth >> 1);
        currentHeight = std::max(1U, currentHeight >> 1);
    }
    
    std::memcpy(m_faceData[faceIndex].data() + offset, data, expectedSize);
    
    return Result::Success;
}

Result DDSImage::save(const char* filepath)
{
    if (filepath == nullptr || m_width == 0 || m_height == 0)
    {
        printf("DDS Error: filepath=%p, width=%u, height=%u\n", filepath, m_width, m_height);
        return Result::InvalidArgument;
    }
    
    FILE* file = fopen(filepath, "wb");
    if (file == nullptr)
    {
        printf("DDS Error: Could not open file %s for writing\n", filepath);
        return Result::FileNotFound;
    }
    
    printf("DDS: Writing file %s (width=%u, height=%u, levels=%u, cubemap=%s, format=%u)\n", 
           filepath, m_width, m_height, m_mipLevels, m_isCubeMap ? "yes" : "no", m_format);
    printf("DDS: Face data sizes: ");
    for (size_t i = 0; i < m_faceData.size(); ++i) {
        printf("[%zu]=%zu ", i, m_faceData[i].size());
    }
    printf("\n");
    
    // Write DDS magic "DDS "
    uint32_t magic = 0x20534444; // "DDS " in little-endian
    if (fwrite(&magic, sizeof(uint32_t), 1, file) != 1)
    {
        printf("DDS Error: Could not write magic\n");
        fclose(file);
        return Result::FileNotFound;
    }
    
    // Setup DDS header - CRITICAL: Order and values matter
    DDS_HEADER header = {};
    header.dwSize = sizeof(DDS_HEADER);
    
    // Standard required flags
    header.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_LINEARSIZE;
    
    // Add mipmap count flag and value only if multiple levels
    if (m_mipLevels > 1)
    {
        header.dwFlags |= DDSD_MIPMAPCOUNT;
        header.dwMipMapCount = m_mipLevels;
    }
    else
    {
        header.dwMipMapCount = 1;
    }
    
    header.dwHeight = m_height;
    header.dwWidth = m_width;
    
    // Calculate total linear size for pitch
    uint32_t currentWidth = m_width;
    uint32_t currentHeight = m_height;
    uint32_t totalSize = 0;
    
    for (uint32_t mip = 0; mip < m_mipLevels; ++mip)
    {
        totalSize += currentWidth * currentHeight * m_bytesPerPixel;
        currentWidth = std::max(1U, currentWidth >> 1);
        currentHeight = std::max(1U, currentHeight >> 1);
    }
    
    // For cubemaps, multiply by 6 faces
    if (m_isCubeMap)
    {
        totalSize *= 6;
    }
    
    header.dwPitchOrLinearSize = totalSize;
    
    // Texture caps - CRITICAL for compatibility
    header.dwCaps = DDSCAPS_TEXTURE;
    
    if (m_mipLevels > 1)
    {
        header.dwCaps |= DDSCAPS_COMPLEX | DDSCAPS_MIPMAP;
    }
    
    if (m_isCubeMap)
    {
        header.dwCaps |= DDSCAPS_COMPLEX;
        header.dwCaps2 = DDSCAPS2_CUBEMAP | DDSCAPS2_CUBEMAP_POSITIVEX | DDSCAPS2_CUBEMAP_NEGATIVEX |
                         DDSCAPS2_CUBEMAP_POSITIVEY | DDSCAPS2_CUBEMAP_NEGATIVEY |
                         DDSCAPS2_CUBEMAP_POSITIVEZ | DDSCAPS2_CUBEMAP_NEGATIVEZ;
    }
    
    // Pixel format - DX10 extended
    header.ddspf.dwSize = sizeof(DDS_PIXELFORMAT);
    header.ddspf.dwFlags = DDPF_FOURCC;
    header.ddspf.dwFourCC = 0x30315844; // "DX10"
    
    // Write main header
    if (fwrite(&header, sizeof(DDS_HEADER), 1, file) != 1)
    {
        printf("DDS Error: Could not write header\n");
        fclose(file);
        return Result::FileNotFound;
    }
    
    // DX10 Extended header - CRITICAL for format specification
    DDS_HEADER_DXT10 dxt10 = {};
    dxt10.dxgiFormat = static_cast<uint32_t>(m_format);
    dxt10.resourceDimension = m_isCubeMap ? 3 : 2; // 3 = TextureCube
    dxt10.miscFlag = m_isCubeMap ? 0x4 : 0; // 0x4 = RESOURCE_MISC_TEXTURECUBE
    dxt10.arraySize = m_isCubeMap ? 1 : 1; // Array size is always 1 for cubemap (contains 6 faces)
    dxt10.miscFlags2 = 0;
    
    if (fwrite(&dxt10, sizeof(DDS_HEADER_DXT10), 1, file) != 1)
    {
        printf("DDS Error: Could not write DX10 header\n");
        fclose(file);
        return Result::FileNotFound;
    }
    
    printf("DDS: Header written successfully\n");
    
    // Write texture data
    // For cubemaps: all mips of face 0, then face 1, etc.
    if (m_isCubeMap)
    {
        for (uint32_t face = 0; face < 6u; ++face)
        {
            printf("DDS: Writing face %u\n", face);
            
            uint32_t w = m_width;
            uint32_t h = m_height;
            
            for (uint32_t mip = 0; mip < m_mipLevels; ++mip)
            {
                size_t mipSize = (size_t)w * h * m_bytesPerPixel;
                
                // Calculate offset for this mip within face data
                size_t offset = 0;
                uint32_t mipW = m_width;
                uint32_t mipH = m_height;
                for (uint32_t m = 0; m < mip; ++m)
                {
                    offset += (size_t)mipW * mipH * m_bytesPerPixel;
                    mipW = std::max(1U, mipW >> 1);
                    mipH = std::max(1U, mipH >> 1);
                }
                
                printf("DDS:   Face %u, Mip %u: offset=%zu, size=%zu (%ux%u)\n", 
                       face, mip, offset, mipSize, w, h);
                
                if (fwrite(m_faceData[face].data() + offset, 1, mipSize, file) != mipSize)
                {
                    printf("DDS Error: Could not write face %u mip %u data\n", face, mip);
                    fclose(file);
                    return Result::FileNotFound;
                }
                
                w = std::max(1U, w >> 1);
                h = std::max(1U, h >> 1);
            }
        }
    }
    else
    {
        // For 2D texture, write all mips
        if (fwrite(m_faceData[0].data(), 1, m_faceData[0].size(), file) != m_faceData[0].size())
        {
            printf("DDS Error: Could not write 2D texture data\n");
            fclose(file);
            return Result::FileNotFound;
        }
    }
    
    printf("DDS: File written successfully\n");
    fclose(file);
    return Result::Success;
}

DXGI_FORMAT DDSImage::getFormatFromVkFormat(uint32_t vkFormat)
{
    // Map Vulkan formats to DXGI formats
    switch (vkFormat)
    {
        case 97:  // VK_FORMAT_R16G16B16A16_SFLOAT
            return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case 109: // VK_FORMAT_R32G32B32A32_SFLOAT
            return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case 37:  // VK_FORMAT_R8G8B8A8_UNORM
            return DXGI_FORMAT_R8G8B8A8_UNORM;
        default:
            return DXGI_FORMAT_R32G32B32A32_FLOAT;
    }
}

} // !IBLLib
