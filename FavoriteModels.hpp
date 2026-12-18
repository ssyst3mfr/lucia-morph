#pragma once

constexpr int favoriteTab = groupCount - 1;

std::wstring favoritePath() {
#ifdef CHECK_MENU
    return moduleFolder() + L"LuciaMorph-test-" + std::to_wstring(GetCurrentProcessId()) + L".favorites";
#else
    return moduleFolder() + L"LuciaMorph.favorites";
#endif
}

bool isFavorite(const PedCatalogEntry* row) {
    const auto& list = tabs[favoriteTab];
    return std::find(list.begin(),list.end(),row) != list.end();
}

void loadFavorites() {
    auto& list = tabs[favoriteTab];
    list.clear();
    FILE* file = nullptr;
    if(_wfopen_s(&file,favoritePath().c_str(),L"r")) return;
    char line[64];
    while(fgets(line,sizeof line,file)) {
        const auto length = strcspn(line,"\r\n");
        if(length != 16 || strspn(line,"0123456789ABCDEFabcdef") != length) continue;
        const auto key = _strtoui64(line,nullptr,16);
        Selection selection;
        if(resolveLook(key,0,1,selection)) {
            const auto row = tabs[selection.tab][selection.index];
            if(!isFavorite(row)) list.push_back(row);
        }
    }
    fclose(file);
}

bool toggleFavorite(const PedCatalogEntry* row) {
    const auto& current = tabs[favoriteTab];
    auto updated = current;
    const auto match = std::find(updated.begin(),updated.end(),row);
    if(match == updated.end()) updated.push_back(row);
    else updated.erase(match);

    const auto path = favoritePath(), temp = path + L".tmp";
    FILE* file = nullptr;
    if(_wfopen_s(&file,temp.c_str(),L"w")) return false;
    bool ok = true;
    for(const auto model : updated) {
        if(fprintf(file,"%016llX\n",model->model_hash64) < 0) { ok=false; break; }
    }
    if(fclose(file) || !ok || !MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp.c_str());
        return false;
    }
    tabs[favoriteTab].swap(updated);
    return true;
}