// App menu controller. Lists are path-based so rescanning cannot retarget a saved song.
void App::startQueue(std::vector<int> q, int track) {
    if (q.empty())
        return;
    activeQueue = std::move(q);
    player.setQueue(activeQueue, track);
}
void App::syncLibrary() {
    if (!saveRecords(
            config + "library.bin",
            {{"favorites", Strings(fav.begin(), fav.end())}, {"history", history}, {"migrated", {}}}))
        message(tr("No se pudo guardar", "Save failed"));
}
void App::writeLists() {
    if (!saveRecords(config + "lists.bin", lists)) {
        lists = loadRecords(config + "lists.bin");
        message(tr("No se pudo guardar", "Save failed"));
    }
}
void App::savePrefs() {
    prefs = {{"seen", {"1"}},
             {"english", {std::to_string(english)}},
             {"adaptive", {std::to_string(adaptive)}},
             {"resume", {std::to_string(resume)}},
             {"economy", {std::to_string(economy)}},
             {"mode", {std::to_string(defaultMode)}},
             {"volume", {std::to_string(volume)}},
             {"sort", {std::to_string(sort)}},
             {"shuffle", {std::to_string(shuffle)}},
             {"repeat", {std::to_string(repeat)}}};
    if (!saveRecords(config + "settings.bin", prefs))
        message(tr("No se pudo guardar", "Save failed"));
}
void App::saveSession() {
    if (resume && s.track >= 0 && (s.status == Status::Playing || s.status == Status::Paused))
        saveRecords(config + "session.bin",
                    {{"last", {paths[s.track], std::to_string(int(s.seconds))}}});
}
void App::tick() {
    if (previousTrack != s.track && s.track >= 0) {
        titleStart = osGetTime();
        updateHome(s.track);
        if (s.status == Status::Playing || s.status == Status::Paused) {
            auto &p = paths[s.track];
            history.erase(std::remove(history.begin(), history.end(), p), history.end());
            history.insert(history.begin(), p);
            if (history.size() > 100)
                history.resize(100);
            syncLibrary();
            if (tab == 2 && filter == 5)
                refresh();
        }
        previousTrack = s.track;
    }
    if (osGetTime() - checkpoint >= 15000) {
        checkpoint = osGetTime();
        if (s.status == Status::Playing)
            saveSession();
    }
}
std::string App::nameInput(const std::string &initial) {
    SwkbdState keyboard;
    swkbdInit(&keyboard, SWKBD_TYPE_NORMAL, 2, 48);
    swkbdSetHintText(&keyboard, tr("Nombre de la lista", "Playlist name"));
    swkbdSetInitialText(&keyboard, initial.c_str());
    char buf[193]{};
    if (swkbdInputText(&keyboard, buf, sizeof buf) != SWKBD_BUTTON_CONFIRM)
        return {};
    std::string result = buf;
    if (result.find_first_not_of(" \t\r\n") == std::string::npos)
        return {};
    return result;
}
void App::panel(Page next) {
    page = next;
    choice = 0;
    entries.clear();
    gestureY = -1;
    auto on = [&](bool value) { return value ? tr("Sí", "On") : tr("No", "Off"); };
    auto option = [&](const char *label, const char *value) {
        entries.emplace_back(std::string(label) + "  ·  " + value);
    };
    switch (page) {
    case Page::None:
        return;
    case Page::Welcome:
        pageTitle = tr("Bienvenido a RetroMusic", "Welcome to RetroMusic");
        entries = {
            tr("Pon tus MP3 en /Music de la SD", "Place your MP3s in /Music on the SD"),
            tr("A reproduce o pausa. L/R cambia de pista.", "A plays or pauses. L/R changes track."),
            tr("Toca el mini reproductor para ver más.", "Tap the mini player for more controls."),
            tr("Empezar", "Get started")};
        break;
    case Page::Settings:
        pageTitle = tabName(3);
        option(tr("Idioma", "Language"), english ? "English" : "Español");
        option(tr("Tema", "Theme"), "Midnight");
        option(tr("Colores adaptativos", "Adaptive colors"), on(adaptive));
        option(tr("Vista inicial", "Default view"), modeName(defaultMode));
        entries.push_back(std::string(tr("Volumen", "Volume")) + "  ·  " + std::to_string(volume) + "%");
        option(tr("Restaurar sesión", "Restore session"), on(resume));
        option(tr("Ahorro de energía", "Power saving"), on(economy));
        entries.push_back(tr("Actualizar biblioteca", "Rescan library"));
        entries.push_back(tr("Acerca de y licencias", "About & licenses"));
        break;
    case Page::About:
        pageTitle = "RetroMusic";
        entries = {"Midnight Edition 1.0.0-beta.1",
                   "PolloDEV · MIT",
                   "Manrope · SIL OFL 1.1",
                   "dr_mp3 · MIT-0   /   stb_image · MIT",
                   "devkitPro · libctru / Citro2D / Citro3D",
                   tr("Licencias completas en el ZIP", "Full license texts in the ZIP")};
        break;
    case Page::Player:
        pageTitle = tr("Reproductor", "Now playing");
        entries = {tr("Reproducir / Pausar", "Play / Pause"), tr("Pista anterior", "Previous track"),
                   tr("Siguiente pista", "Next track"), tr("Ver cola", "View queue"),
                   tr("Añadir pista a la cola", "Append track to queue")};
        option(tr("Aleatorio", "Shuffle"), on(shuffle));
        {
            const char *repeats[] = {tr("No", "Off"), tr("Una", "One"), tr("Todas", "All")};
            option(tr("Repetir", "Repeat"), repeats[repeat]);
        }
        entries.push_back(tr("Retroceder 5 s", "Back 5 s"));
        entries.push_back(tr("Avanzar 5 s", "Forward 5 s"));
        entries.push_back(tr("Bajar volumen", "Volume down"));
        entries.push_back(tr("Subir volumen", "Volume up"));
        break;
    case Page::Modes:
        pageTitle = tr("Modo visual", "Visual mode");
        for (int j = 0; j < 3; ++j)
            entries.push_back(modeName(j));
        break;
    case Page::Queue:
        activeQueue = player.queueSnapshot();
        pageTitle = tr("Cola", "Queue");
        for (int i : activeQueue)
            entries.push_back(info[i].title);
        break;
    case Page::Library:
        pageTitle = tr("Colección", "Collection");
        entries = {tr("Canciones", "Songs"), tr("Favoritas", "Favorites"), tr("Artistas", "Artists"),
                   tr("Álbumes", "Albums"),  tr("Géneros", "Genres"),      tr("Historial", "History")};
        break;
    case Page::Groups: {
        pageTitle = tr("Seleccionar", "Select");
        std::set<std::string> values;
        for (auto &t : info)
            values.insert(filter == 2 ? t.artist : filter == 3 ? t.album : t.genre);
        groups.assign(values.begin(), values.end());
        for (auto &v : groups)
            entries.push_back(v.empty() ? tr("Sin etiqueta", "Untagged") : v);
        break;
    }
    case Page::Lists:
        pageTitle = tr("Mis listas", "Playlists");
        entries = {tr("+ Crear lista", "+ Create playlist")};
        for (auto &kv : lists)
            entries.push_back(kv.first);
        break;
    case Page::List:
        pageTitle = listName;
        entries = {tr("Reproducir", "Play"),         tr("Reproducir aleatoriamente", "Shuffle play"),
                   tr("Añadir canción", "Add song"), tr("Editar canciones", "Edit tracks"),
                   tr("Renombrar", "Rename"),        tr("Eliminar lista", "Delete playlist")};
        break;
    case Page::Add:
    case Page::Append:
        pageTitle = tr("Añadir canción", "Add song");
        for (auto &t : info)
            entries.push_back(t.title);
        break;
    case Page::Members:
        pageTitle = listName;
        for (auto &p : lists[listName]) {
            auto it = std::lower_bound(paths.begin(), paths.end(), p);
            entries.push_back(it != paths.end() && *it == p ? info[it - paths.begin()].title
                                                            : trackTitle(p));
        }
        break;
    case Page::Member:
        pageTitle = trackTitle(lists[listName][member]);
        entries = {tr("Subir posición", "Move up"), tr("Bajar posición", "Move down"),
                   tr("Quitar de la lista", "Remove from playlist")};
        break;
    case Page::Delete:
        pageTitle = tr("¿Eliminar esta lista?", "Delete this playlist?");
        entries = {tr("Cancelar", "Cancel"), tr("Eliminar solo la lista", "Delete playlist only")};
        break;
    }
}
void App::activate(int n) {
    if (n < 0 || n >= int(entries.size()))
        return;
    Page current = page;
    switch (current) {
    case Page::Welcome:
        savePrefs();
        openTab(0);
        return;
    case Page::Settings:
        switch (n) {
        case 0:
            english = !english;
            break;
        case 1:
        case 8:
            panel(Page::About);
            return;
        case 2:
            adaptive = !adaptive;
            break;
        case 3:
            defaultMode = (defaultMode + 1) % 3;
            setMode(defaultMode);
            break;
        case 4: {
            int old = volume;
            volume = (volume + 10) % 110;
            player.send(Action::Volume, volume - old);
            break;
        }
        case 5:
            resume = !resume;
            if (!resume)
                saveRecords(config + "session.bin", {});
            break;
        case 6:
            economy = !economy;
            break;
        case 7:
            rescan = true;
            return;
        }
        savePrefs();
        break;
    case Page::About:
        panel(Page::Settings);
        return;
    case Page::Player:
        switch (n) {
        case 0:
            player.send(Action::Toggle);
            break;
        case 1:
            player.send(Action::Previous);
            break;
        case 2:
            player.send(Action::Next);
            break;
        case 3:
            panel(Page::Queue);
            return;
        case 4:
            panel(Page::Append);
            return;
        case 5:
            shuffle = !shuffle;
            player.send(Action::Shuffle, shuffle);
            savePrefs();
            break;
        case 6:
            repeat = (repeat + 1) % 3;
            player.send(Action::Repeat, repeat);
            savePrefs();
            break;
        case 7:
        case 8:
            player.send(Action::Seek, n == 7 ? -5 : 5);
            break;
        case 9:
        case 10: {
            int old = volume;
            volume = std::clamp(volume + (n == 9 ? -10 : 10), 0, 100);
            player.send(Action::Volume, volume - old);
            savePrefs();
            break;
        }
        }
        break;
    case Page::Queue:
        startQueue(activeQueue, activeQueue[n]);
        panel(Page::Player);
        return;
    case Page::Append:
        if (activeQueue.size() >= 4096) {
            message(tr("Cola llena", "Queue full"));
            return;
        }
        activeQueue.push_back(n);
        player.send(Action::Append, n);
        panel(Page::Player);
        return;
    case Page::Modes:
        setMode(n);
        openTab(tab);
        return;
    case Page::Library:
        filter = n;
        cursor = 0;
        if (n >= 2 && n <= 4)
            panel(Page::Groups);
        else
            openTab(2);
        return;
    case Page::Groups:
        group = groups[n];
        openTab(2);
        return;
    case Page::Lists:
        if (!n) {
            auto name = nameInput("");
            if (name.empty())
                return;
            if (lists.count(name)) {
                message(tr("Este nombre ya existe", "Name already exists"));
                return;
            }
            lists[name] = {};
            listName = name;
            writeLists();
        } else
            listName = entries[n];
        if (lists.count(listName))
            panel(Page::List);
        else
            panel(Page::Lists);
        return;
    case Page::List:
        if (n <= 1) {
            std::vector<int> q;
            for (auto &p : lists[listName]) {
                auto it = std::lower_bound(paths.begin(), paths.end(), p);
                if (it != paths.end() && *it == p)
                    q.push_back(it - paths.begin());
            }
            if (q.empty()) {
                message(tr("Lista vacía o archivos ausentes", "Empty or missing tracks"));
                return;
            }
            shuffle = n == 1;
            player.send(Action::Shuffle, shuffle);
            savePrefs();
            int firstTrack = shuffle ? q[osGetTime() % q.size()] : q.front();
            startQueue(std::move(q), firstTrack);
            panel(Page::Player);
            return;
        }
        if (n == 2) {
            panel(Page::Add);
            return;
        }
        if (n == 3) {
            panel(Page::Members);
            return;
        }
        if (n == 4) {
            auto name = nameInput(listName);
            if (name.empty() || name == listName)
                return;
            if (lists.count(name)) {
                message(tr("Este nombre ya existe", "Name already exists"));
                return;
            }
            lists[name] = std::move(lists[listName]);
            lists.erase(listName);
            listName = name;
            writeLists();
            panel(Page::Lists);
            return;
        }
        panel(Page::Delete);
        return;
    case Page::Delete:
        if (n) {
            lists.erase(listName);
            writeLists();
        }
        panel(Page::Lists);
        return;
    case Page::Add: {
        auto &songs = lists[listName];
        if (std::find(songs.begin(), songs.end(), paths[n]) == songs.end()) {
            songs.push_back(paths[n]);
            writeLists();
        }
        panel(Page::List);
        return;
    }
    case Page::Members:
        member = n;
        panel(Page::Member);
        return;
    case Page::Member: {
        auto &songs = lists[listName];
        if (n == 2)
            songs.erase(songs.begin() + member);
        else {
            int dest = std::clamp(member + (n == 0 ? -1 : 1), 0, int(songs.size()) - 1);
            std::swap(songs[member], songs[dest]);
        }
        writeLists();
        panel(Page::Members);
        return;
    }
    case Page::None:
        return;
    }
    panel(current);
    choice = std::min(n, int(entries.size()) - 1);
}
void App::panelDraw() {
    d.text(pageTitle, 10, 1, 19, paper, 247);
    d.text(tr("Atrás", "Back"), 261, 6, 12, accent);
    int first = choice / 5 * 5;
    for (int j = first; j < int(entries.size()) && j < first + 5; ++j) {
        int y = 31 + (j - first) * 24;
        if (j == choice)
            round(7, y, 306, 23, 6, mix(surface, accent, .16f));
        d.text(entries[j], 14, y + 2, 12, paper, 291);
    }
    if (entries.empty())
        d.text(tr("Sin canciones", "No tracks"), 14, 58, 13, soft);
    if (entries.size() > 5) {
        d.text("<", 12, 151, 13, accent);
        if (page == Page::Player) {
            rect(53, 158, 214, 2, surface);
            rect(53, 158, 214 * progress(), 2, accent);
            disc(53 + 214 * progress(), 159, 3, accent);
        } else
            d.text(std::to_string(choice / 5 + 1) + " / " + std::to_string((entries.size() + 4) / 5),
                   138, 152, 11, soft);
        d.text(">", 290, 151, 13, accent);
    }
}
void App::panelInput(u32 k) {
    auto back = [&]() {
        switch (page) {
        case Page::Welcome:
            savePrefs();
            openTab(0);
            return;
        case Page::Settings:
            openTab(0);
            return;
        case Page::About:
            panel(Page::Settings);
            return;
        case Page::Groups:
            panel(Page::Library);
            return;
        case Page::List:
            panel(Page::Lists);
            return;
        case Page::Add:
        case Page::Members:
        case Page::Delete:
            panel(Page::List);
            return;
        case Page::Member:
            panel(Page::Members);
            return;
        case Page::Append:
        case Page::Queue:
            panel(Page::Player);
            return;
        default:
            openTab(tab);
        }
    };
    int end = std::max(0, int(entries.size()) - 1);
    if (k & KEY_B) {
        back();
        return;
    }
    if (k & KEY_SELECT) {
        if (page == Page::Welcome)
            savePrefs();
        openTab((tab + 1) % 4);
        return;
    }
    if (k & KEY_L)
        player.send(Action::Previous);
    if (k & KEY_R)
        player.send(Action::Next);
    if (k & KEY_X) {
        setMode((mode + 1) % 3);
        return;
    }
    if (k & KEY_Y)
        favorite();
    if (k & KEY_UP)
        choice = std::max(0, choice - 1);
    if (k & KEY_DOWN)
        choice = std::min(end, choice + 1);
    if (k & KEY_LEFT)
        choice = std::max(0, choice - 5);
    if (k & KEY_RIGHT)
        choice = std::min(end, choice + 5);
    if (k & KEY_A) {
        activate(choice);
        return;
    }
    if (k & KEY_TOUCH) {
        touchPosition pos;
        hidTouchRead(&pos);
        int x = pos.px, y = pos.py;
        if (y >= 169) {
            if (page == Page::Welcome)
                savePrefs();
            touch(x, y);
            return;
        }
        if (y < 27 && x > 247) {
            back();
            return;
        }
        if (page == Page::Player && y >= 151 && x >= 52 && x <= 268) {
            player.send(Action::Seek,
                        int(s.duration * std::clamp((x - 53) / 214.f, 0.f, 1.f) - s.seconds));
            return;
        }
        if (y >= 151 && entries.size() > 5) {
            choice = x < 160 ? std::max(0, choice / 5 * 5 - 5) : std::min(end, (choice / 5 + 1) * 5);
            return;
        }
        if (y >= 31 && y < 151) {
            int sel = choice / 5 * 5 + (y - 31) / 24;
            if (sel < int(entries.size())) {
                choice = sel;
                activate(sel);
            }
        }
    }
}
