// Mofura's descriptor heap and graphics queue are shared by the indexed player pass.
struct ZephyrGPU {
    ZephyrRig rig;
    Buffer vertices, indices;
    ComPtr<ID3D12Resource> jackets;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu{};
    D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
    void upload(D3D12RHI &r, ID3D12GraphicsCommandList *cl, Buffer &staging) {
        vector<ZephyrRig::VertexData> points;
        vector<uint32_t> tris;
        rig.read(points, tris);
        auto copyGeometry = [&](auto &src, Buffer &dst) {
            size_t bytes = src.size() * sizeof(src[0]);
            dst.init(r, bytes);
            memcpy(dst.map(), src.data(), bytes);
            dst.unmap();
        };
        vector<ZephyrRig::DeformVertex> expanded(points.size());
        for (size_t i = 0; i < points.size(); i++)
            expanded[i].body = points[i];
        copyGeometry(expanded, vertices);
        copyGeometry(tris, indices);
        HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        struct Guard {
            HRESULT code;
            ~Guard() {
                if (SUCCEEDED(code))
                    CoUninitialize();
            }
        } guard{co};
        ComPtr<IWICImagingFactory> factory;
        hr(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
        const wchar_t *parts[] = {L"Bangs", L"Hair",  L"Face",  L"Body", L"Down",    L"Up",    L"Eye",
                                  L"Star",  L"Sword", L"DownN", L"UpN",  L"BangsHM", L"HairHM"};
        constexpr unsigned layers = unsigned(std::size(parts)), mips = 12, side = 2048;
        auto device = r.GetDevice();
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = desc.Height = side;
        desc.DepthOrArraySize = layers;
        desc.MipLevels = mips;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        heap.CreationNodeMask = heap.VisibleNodeMask = 1;
        hr(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                           nullptr, IID_PPV_ARGS(&jackets)));
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprints[layers * mips]{};
        UINT64 bytes = 0;
        device->GetCopyableFootprints(&desc, 0, layers * mips, 0, footprints, nullptr, nullptr, &bytes);
        staging.init(r, bytes);
        auto dst = static_cast<BYTE *>(staging.map());
        vector<BYTE> rgba(side * side * 4);
        for (unsigned i = 0; i < layers; i++) {
            auto path = fs::path("Content/Yangyang") / (wstring(parts[i]) + L".png");
            ComPtr<IWICBitmapDecoder> decoder;
            hr(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                  WICDecodeMetadataCacheOnDemand, &decoder));
            ComPtr<IWICBitmapFrameDecode> frame;
            hr(decoder->GetFrame(0, &frame));
            UINT width, height;
            hr(frame->GetSize(&width, &height));
            check(width == height && (width == side || width == side / 2), "Unexpected costume texture size");
            ComPtr<IWICFormatConverter> converter;
            hr(factory->CreateFormatConverter(&converter));
            hr(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                     nullptr, 0, WICBitmapPaletteTypeCustom));
            if (width != side) {
                ComPtr<IWICBitmapScaler> scale;
                hr(factory->CreateBitmapScaler(&scale));
                hr(scale->Initialize(converter.Get(), side, side, WICBitmapInterpolationModeLinear));
                hr(scale->CopyPixels(nullptr, side * 4, UINT(rgba.size()), rgba.data()));
            } else
                hr(converter->CopyPixels(nullptr, side * 4, UINT(rgba.size()), rgba.data()));
            for (unsigned mip = 0, n = side; mip < mips; mip++, n /= 2) {
                auto &fp = footprints[i * mips + mip];
                for (unsigned row = 0; row < n; row++)
                    memcpy(dst + fp.Offset + row * fp.Footprint.RowPitch, rgba.data() + row * n * 4, n * 4);
                D3D12_TEXTURE_COPY_LOCATION src{}, target{};
                src.pResource = staging.res();
                src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                src.PlacedFootprint = fp;
                target.pResource = jackets.Get();
                target.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                target.SubresourceIndex = i * mips + mip;
                cl->CopyTextureRegion(&target, 0, 0, 0, &src, nullptr);
                // Box filter into the beginning of normal cached memory, never read from the upload heap.
                for (unsigned y = 0; y < n / 2; y++)
                    for (unsigned x = 0; x < n / 2; x++) {
                        unsigned origin = (y * n + x) * 8;
                        for (unsigned k = 0; k < 4; k++) {
                            auto p = rgba.data() + origin + k;
                            rgba[(y * (n / 2) + x) * 4 + k] =
                                BYTE((p[0] + p[4] + p[n * 4] + p[n * 4 + 4] + 2) / 4);
                        }
                    }
            }
        }
        staging.unmap();
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition = {jackets.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                              D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE};
        cl->ResourceBarrier(1, &barrier);
        check(r.AllocateShaderVisibleDescriptor(cpu, gpu), "Cannot allocate player texture descriptor");
        device->CreateShaderResourceView(jackets.Get(), nullptr, cpu);
    }
    void draw(ID3D12GraphicsCommandList *cl, Buffer &pose, const PlayerPose &s, ID3D12PipelineState *pass) {
        cl->SetPipelineState(pass);
        cl->SetGraphicsRootDescriptorTable(4, gpu);
        cl->SetGraphicsRootConstantBufferView(5, pose.res()->GetGPUVirtualAddress());
        auto vb = vertices.view(sizeof(ZephyrRig::DeformVertex));
        cl->IASetVertexBuffers(0, 1, &vb);
        D3D12_INDEX_BUFFER_VIEW ib{indices.res()->GetGPUVirtualAddress(), rig.allIndices * 4,
                                   DXGI_FORMAT_R32_UINT};
        cl->IASetIndexBuffer(&ib);
        bool sword = !s.ride && !s.glide && !s.preview && s.attack > 0 && s.job == 0;
        cl->DrawIndexedInstanced(sword ? rig.allIndices : rig.bodyIndices, 1, 0, 0, 0);
    }
};
