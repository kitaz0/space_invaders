#include "staging_texture.h"

#include "common/string_util.h"

#include <fstream>

using Microsoft::WRL::ComPtr;

namespace D3D11 {

StagingTexture::StagingTexture(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx, uint32_t width,
                               uint32_t height, DXGI_FORMAT format)
    : m_device(pDevice), m_ctx(pCtx), m_texture(nullptr), m_desc() {
    m_desc.Width = static_cast<UINT>(width);
    m_desc.Height = static_cast<UINT>(height);
    m_desc.MipLevels = 1;
    m_desc.ArraySize = 1;
    m_desc.Format = format;
    m_desc.SampleDesc.Count = 1;
    m_desc.SampleDesc.Quality = 0;
    m_desc.Usage = D3D11_USAGE_STAGING;
    m_desc.BindFlags = 0;
    m_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    m_desc.MiscFlags = 0;
    HR(m_device->CreateTexture2D(&m_desc, NULL, m_texture.GetAddressOf()));
}

StagingTexture::StagingTexture(ID3D11Device* pDevice, ID3D11DeviceContext* pCtx,
                               ComPtr<ID3D11Texture2D> pTexture)
    : m_device(pDevice), m_ctx(pCtx), m_texture(pTexture), m_desc() {
    pTexture->GetDesc(&m_desc);
}

std::unique_ptr<StagingTexture> StagingTexture::loadFromFile(ID3D11Device* pDevice,
                                                             ID3D11DeviceContext* pCtx,
                                                             const std::filesystem::path& path) {
    int width = 0;
    int height = 0;
    int channels = 0;
    int desiredChannels = 1;

    // Assume 32 bits per pixel aka 4 bytes per pixel
    const int bpp = 1;

    auto pathStr = path.string();

    // uint8_t* data = stbi_load(pathStr.c_str(), &width, &height, &channels, desiredChannels);

    // if (!data) {
    //     LOG_INFO(Common::Logger::Class::VideoBackend,
    //              "Failed to load image {}. Fallback using DDSTextureLoader.", pathStr);

    //    ComPtr<ID3D11Resource> resource;
    //    HRESULT hr =
    //        DirectX::CreateDDSTextureFromFile(pDevice, Common::stringToWString(pathStr).c_str(),
    //                                          resource.ReleaseAndGetAddressOf(), nullptr);

    //    if (FAILED(hr)) {
    //        LOG_WARNING(Common::Logger::Class::VideoBackend,
    //                    "Failed to load image {}. Fallback to default texture.", pathStr);
    //        // return getDefaultTexture();
    //        return nullptr;
    //    }

    //    ComPtr<ID3D11Texture2D> texture;
    //    resource.As(&texture);

    //    return std::make_unique<StagingTexture>(pDevice, pCtx, texture);
    //}

    // REMOVE ME
    std::vector<uint8_t> image;
    std::vector<uint8_t> processedImage;
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        // LOG_ERROR(Common::Logger::Class::Interpreter, "Failed to open file: ",
        // filePath.string());
    }

    // Get the size of the file
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    image.resize(fileSize);
    processedImage.resize(fileSize * 8);

    // Read the file into the buffer
    if (file.read(reinterpret_cast<char*>(image.data()), fileSize)) {
        std::cout << "File read successfully." << std::endl;
        // Process the buffer here
    } else {
        std::cerr << "Failed to read file." << std::endl;
    }

    auto unpackFramebuffer = [](std::span<uint8_t> framebuffer, std::span<uint8_t> texture) {
        const int sourceWidth = 28;
        const int sourceHeight = 32;

        const int targetWidth = 224;
        const int targetHeight = 256;

        for (int x = 0; x < targetWidth; x++) {
            for (int y = 0; y < sourceHeight; y++) {
                uint8_t byte = framebuffer[y + sourceHeight * x];

                for (int bit = 7; bit >= 0; --bit) {
                    uint8_t pixelValue = (byte & (1 << bit)) ? 0xff : 0; // White for 1, black for

                    auto targetY = 8 * y + (7 - bit);
                    auto pixelIndex = targetY + targetHeight * x;
                    texture[pixelIndex] = pixelValue;
                }
            }
        }
    };
    unpackFramebuffer(image, processedImage);
    width = 224;
    height = 256;
    // END REMOVE ME

    // DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
    DXGI_FORMAT format = DXGI_FORMAT_R8_UNORM;
    auto buffer = std::make_unique<StagingTexture>(pDevice, pCtx, width, height, format);

    // auto imageSpan = std::span<uint8_t>(data, width * height);
    // buffer->setData(imageSpan, width, height, width * bpp);

    // REMOVE ME
    buffer->setData(processedImage, width, height, width * bpp);
    // END REMOVE ME

    // stbi_image_free(data);

    return buffer;
}

} // namespace D3D11