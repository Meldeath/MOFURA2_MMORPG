// Static BC1 architecture or BC3 vegetation array. Each source layer includes its own 1024 -> 4 mip chain.
struct VistaGPU {
    ComPtr<ID3D12Resource> layers;
    D3D12_CPU_DESCRIPTOR_HANDLE cpu{};
    D3D12_GPU_DESCRIPTOR_HANDLE gpu{};

    void upload(D3D12RHI &r, ID3D12GraphicsCommandList *cl, Buffer &staging, bool grove = false,
                unsigned costumes = 0) {
        constexpr UINT side = 1024, mips = 9;
        const UINT baseLayers = costumes ? costumes : grove ? 24 : 48;
        const UINT count = baseLayers + (grove ? 8 : 0);
        const char *file = costumes ? "Content/Cast.bc3" : grove ? "Content/Grove.bc3" : "Content/Vista.bc1";
        ifstream in(file, ios::binary);
        array<UINT, 4> hdr{};
        check(in.read(reinterpret_cast<char *>(hdr.data()), sizeof(hdr)) &&
                  hdr == array<UINT, 4>{costumes ? 0x33434243u
                                        : grove  ? 0x33434247u
                                                 : 0x31434256u,
                                        baseLayers, side, mips},
              string("Missing or incompatible ") + file);
        auto device = r.GetDevice();
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = desc.Height = side;
        desc.DepthOrArraySize = UINT16(count);
        desc.MipLevels = mips;
        desc.Format = (grove || costumes) ? DXGI_FORMAT_BC3_UNORM : DXGI_FORMAT_BC1_UNORM;
        desc.SampleDesc.Count = 1;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        heap.CreationNodeMask = heap.VisibleNodeMask = 1;
        hr(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST,
                                           nullptr, IID_PPV_ARGS(&layers)));
        const UINT total = count * mips;
        vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> fp(total);
        vector<UINT> rows(total);
        vector<UINT64> stride(total);
        UINT64 bytes = 0;
        device->GetCopyableFootprints(&desc, 0, total, 0, fp.data(), rows.data(), stride.data(), &bytes);
        staging.init(r, bytes);
        auto dst = static_cast<char *>(staging.map());
        for (UINT i = 0; i < total; i++) {
            if (grove && i == baseLayers * mips) {
                // The second file occupies layers 24..31 of the same GPU array.
                in.close();
                in.open("Content/Reed.bc3", ios::binary);
                check(in.read(reinterpret_cast<char *>(hdr.data()), sizeof(hdr)) &&
                          hdr == array<UINT, 4>{0x33434252u, count - baseLayers, side, mips},
                      "Missing or incompatible Content/Reed.bc3");
            }
            auto ptr = dst + fp[i].Offset;
            auto pitch = fp[i].Footprint.RowPitch;
            if (pitch == stride[i])
                in.read(ptr, streamsize(pitch * rows[i]));
            else
                for (UINT row = 0; row < rows[i]; row++)
                    in.read(ptr + row * pitch, streamsize(stride[i]));
            check(bool(in), "Truncated scenery texture");
            D3D12_TEXTURE_COPY_LOCATION src{}, target{};
            src.pResource = staging.res();
            src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            src.PlacedFootprint = fp[i];
            target.pResource = layers.Get();
            target.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            target.SubresourceIndex = i;
            cl->CopyTextureRegion(&target, 0, 0, 0, &src, nullptr);
        }
        staging.unmap();
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition = {layers.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                              D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE};
        cl->ResourceBarrier(1, &barrier);
        check(r.AllocateShaderVisibleDescriptor(cpu, gpu), "Scenery texture descriptor");
        device->CreateShaderResourceView(layers.Get(), nullptr, cpu);
    }
};
