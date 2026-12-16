// The CI gallery uses only the deterministic built-in scene; no user saves.
void writeFrame(const Renderer::Pixels& pixels,int k) {
    fs::create_directories("style-frames");
    char name[96]{};
    std::snprintf(name,sizeof(name),"style-frames/%02d-%s.bmp",k,styles[k].key);
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER info{};
    file.bfType=0x4D42;
    file.bfOffBits=sizeof(file)+sizeof(info);
    file.bfSize=file.bfOffBits+DWORD(pixels.rgba.size()*4);
    info.biSize=sizeof(info);
    info.biWidth=LONG(pixels.width);
    info.biHeight=-LONG(pixels.height);
    info.biPlanes=1;
    info.biBitCount=32;
    info.biCompression=BI_RGB;
    std::ofstream stream(name,std::ios::binary);
    stream.write(reinterpret_cast<const char*>(&file),sizeof(file));
    stream.write(reinterpret_cast<const char*>(&info),sizeof(info));
    for(auto v:pixels.rgba){
        uint32_t bgra=(v&0xFF00FF00u)|((v&255)<<16)|((v>>16)&255);
        stream.write(reinterpret_cast<const char*>(&bgra),4);
    }
    stream.close();
    if(!stream)throw std::runtime_error("Style gallery write error");
}

void verifyStyles(Renderer& r,const Room& room){
    if(!r.hasEffects())throw std::runtime_error("Styles unavailable: "+r.effectFailure());
    const bool gallery=GetEnvironmentVariableW(L"PR_WRITE_TEST_FRAMES",nullptr,0)>0;
    Renderer::Pixels frame;
    std::vector<uint32_t> standard;
    std::set<uint64_t> hashes;
    r.grid=false;
    for(int k=0;k<styleCount;++k){
        r.visual.select(k);
        r.draw(room,0,{},0,&frame);
        auto& data=frame.rgba;
        if(data.empty()||std::count(data.begin(),data.end(),data.front())>int(data.size()*99/100))
            throw std::runtime_error(std::string("Flat frame: ")+styles[k].key);
        if(!k)standard=data;
        uint64_t hash=14695981039346656037ull;
        size_t changed=0;
        for(size_t p=0;p<data.size();++p){
            uint32_t rgb=data[p]&0xFFFFFF;
            hash=(hash^rgb)*1099511628211ull;
            if(rgb!=(standard[p]&0xFFFFFF))++changed;
        }
        if(!hashes.insert(hash).second||(k&&changed<data.size()/100))
            throw std::runtime_error(std::string("Duplicate effect: ")+styles[k].key);
        std::printf("Style %s: %zu distinct pixels from standard\n",styles[k].key,changed);
        if(gallery)writeFrame(frame,k);
    }
    auto full=frame.rgba;
    r.visual.strength=50;
    r.draw(room,0,{},0,&frame);
    if(frame.rgba==standard||frame.rgba==full)throw std::runtime_error("Style strength");
    r.visual.held=true;
    r.draw(room,0,{},0,&frame);
    if(frame.rgba!=standard)throw std::runtime_error("Standard comparison mismatch");
    r.visual={};
    r.grid=true;
}

void verifyMarkers(Renderer& r,const Room& room) {
    Renderer::Pixels frame;
    auto requireColor=[&](uint32_t color) {
        if(std::count(frame.rgba.begin(),frame.rgba.end(),color)<6)
            throw std::runtime_error("Lost selection color in stylized view");
    };
    r.visual.select(14);
    r.draw(room,room.items.front().id,{},0,&frame);
    requireColor(0xFF73CEF3); // RGBA8 in little-endian order
    Item overlap=room.items[1];
    overlap.id=0;
    overlap.x+=.1f;
    r.draw(room,0,overlap,0,&frame);
    requireColor(0xFF4F57FF);
    if(!findSpace(room,overlap))throw std::runtime_error("No space for marker");
    r.draw(room,0,overlap,0,&frame);
    requireColor(0xFFB0DF30);
    r.visual={};
}
