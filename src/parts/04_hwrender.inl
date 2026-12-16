// Retro Perceptual: render por hardware de los núcleos (D3D11).
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ render por hardware (D3D11, PS2)
// El núcleo dibuja con nuestro dispositivo. Versión 2 de la interfaz: el contexto inmediato se comparte
// por turnos con un candado (los hilos del núcleo y este programa); el núcleo nombra su textura y la
// copiamos dentro de la tarjeta al recibirla, así la suya queda libre al instante.
struct HwIfaceD3D11 {
    retro_hw_render_interface_type interface_type; unsigned interface_version; void* handle;
    ID3D11Device* device; ID3D11DeviceContext* context; D3D_FEATURE_LEVEL featureLevel; pD3DCompile D3DCompile;
    bool (*lock_context)(void*); void (*unlock_context)(void*); void (*set_texture)(void*, ID3D11Texture2D*);
    unsigned (*get_sync_index)(void*); unsigned (*get_sync_index_mask)(void*); void (*wait_sync_index)(void*);
};
struct HwNegoD3D11 { retro_hw_render_context_negotiation_interface_type interface_type; unsigned interface_version; unsigned max_render_interface_version; };
static CRITICAL_SECTION gCtxCs; static volatile bool gCtxFrontUsed = true;
struct CtxLock { CtxLock() { EnterCriticalSection(&gCtxCs); } ~CtxLock() { gCtxFrontUsed = true; LeaveCriticalSection(&gCtxCs); } };
static retro_hw_render_callback gHw{}; static bool gHwCore = false; static unsigned gHwVersion = 1;
static ID3D11Texture2D* gHwSetTex = nullptr;                   // la que nombró el núcleo (versión 2)
static ID3D11Texture2D* gHwCopy = nullptr; static ID3D11ShaderResourceView* gHwSRV = nullptr;
static bool gHwFrame = false;                                  // el cuadro actual llegó por la tarjeta
static HwIfaceD3D11 gHwIface{};
static bool hwLock(void*) { EnterCriticalSection(&gCtxCs); bool r = gCtxFrontUsed; gCtxFrontUsed = false; return r; }
static void hwUnlock(void*) { LeaveCriticalSection(&gCtxCs); }
static void hwSetTex(void*, ID3D11Texture2D* t) { gHwSetTex = t; }
static unsigned hwSyncIndex(void*) { return 0; }
static unsigned hwSyncMask(void*) { return 1; }
static void hwWaitSync(void*) {}                               // la copia ya se hizo dentro de video_refresh
static DXGI_FORMAT srvFormat(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
    case DXGI_FORMAT_B8G8R8A8_TYPELESS: return DXGI_FORMAT_B8G8R8A8_UNORM;
    case DXGI_FORMAT_R10G10B10A2_TYPELESS: return DXGI_FORMAT_R10G10B10A2_UNORM;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS: return DXGI_FORMAT_R16G16B16A16_FLOAT;
    default: return f;
    }
}
// Recibe el cuadro del núcleo: copia la región w×h a una textura propia (sin pasar por la memoria del sistema)
static void hwTakeFrame(unsigned w, unsigned h, ID3D11ShaderResourceView* given = nullptr) {
    CtxLock L;
    ID3D11Texture2D* src = given ? nullptr : gHwSetTex; bool rel = false;
    if (!src) {   // versión 1: la vista que dejó en la ranura 0 del sombreador de píxeles (o la que pasó en el cuadro)
        ID3D11ShaderResourceView* v = given; if (v) v->AddRef(); else ctx->PSGetShaderResources(0, 1, &v);
        if (v) { ID3D11Resource* r = nullptr; v->GetResource(&r); v->Release();
                 if (r) { r->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&src); r->Release(); rel = src != nullptr; } }
    }
    if (!src) return;
    D3D11_TEXTURE2D_DESC sd{}; src->GetDesc(&sd);
    if (w > sd.Width) w = sd.Width; if (h > sd.Height) h = sd.Height;
    D3D11_TEXTURE2D_DESC cd{}; if (gHwCopy) gHwCopy->GetDesc(&cd);
    if (!gHwCopy || cd.Width < w || cd.Height < h || cd.Format != sd.Format) {
        if (gHwSRV) { gHwSRV->Release(); gHwSRV = nullptr; } if (gHwCopy) { gHwCopy->Release(); gHwCopy = nullptr; }
        D3D11_TEXTURE2D_DESC t{}; t.Width = std::max(w, 16u); t.Height = std::max(h, 16u); t.MipLevels = 1; t.ArraySize = 1; t.Format = sd.Format;
        t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &gHwCopy))) {
            D3D11_SHADER_RESOURCE_VIEW_DESC vd{}; vd.Format = srvFormat(sd.Format); vd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; vd.Texture2D.MipLevels = 1;
            dev->CreateShaderResourceView(gHwCopy, &vd, &gHwSRV);
            logf("Cuadro por la tarjeta: %ux%u, formato %d\n", w, h, (int)sd.Format);
        }
    }
    if (gHwCopy) {
        D3D11_BOX b{ 0, 0, 0, w, h, 1 };
        ctx->CopySubresourceRegion(gHwCopy, 0, 0, 0, 0, src, 0, &b);
        gFW = w; gFH = h; gHwFrame = true; gNewFrame = true;
        if (gRecOn && !gSlowMo) recHw(w, h, sd.Format);
    }
    if (rel) src->Release();
}
static volatile bool gVarDirty = false;   // una opción cambió: el núcleo la vuelve a leer en el próximo cuadro
static int scaleCfg(int sys) { return gSys == sys ? cfg.scale : gCfgSys[sys].scale; }
static int psxScaleCfg() { return scaleCfg(SYS_PS1); }
static int ilaceCfg(int sys) { return gSys == sys ? cfg.ilaceTv : gCfgSys[sys].ilaceTv; }
static void coreMsg(const std::wstring& m, DWORD ms);
static bool RETRO_CALLCONV envCb(unsigned cmd, void* data) {
    cmd &= ~RETRO_ENVIRONMENT_EXPERIMENTAL;
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char**)data = gSysDirU8.c_str(); return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: {   // la segunda copia guarda aparte: nunca pisa las tarjetas de memoria
        static std::string second; if (second.empty()) second = gSaveDirU8 + "\\..\\segunda\\partidas";
        *(const char**)data = gInSecond ? second.c_str() : gSaveDirU8.c_str(); return true; }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
        if (!data) return false;
        auto f = *(const retro_pixel_format*)data;
        if (f == RETRO_PIXEL_FORMAT_RGB565 || f == RETRO_PIXEL_FORMAT_XRGB8888 || f == RETRO_PIXEL_FORMAT_0RGB1555) { gFmt = f; return true; }
        return false;
    }
    case RETRO_ENVIRONMENT_GET_DISK_CONTROL_INTERFACE_VERSION: *(unsigned*)data = 1; return true;
    case RETRO_ENVIRONMENT_SET_DISK_CONTROL_INTERFACE:
    case RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE: {
        if (gInSecond) return true;   // la segunda copia (adelanto de cuadros) no maneja los discos
        gDisk = {};
        // un puntero nulo retira la interfaz: Genesis Plus GX la ofrece al iniciar (por el Mega CD) y la retira
        // al cargar un cartucho
        if (!data) { gDiskOk = false; logf("El núcleo retiró el cambio de disco (cartucho)\n"); return true; }
        if (cmd == RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE) gDisk = *(const retro_disk_control_ext_callback*)data;
        else memcpy(&gDisk, data, sizeof(retro_disk_control_callback));
        gDiskOk = gDisk.get_num_images && gDisk.set_image_index && gDisk.set_eject_state;
        logf("El núcleo maneja discos (cambio de disco disponible)\n");
        return true;
    }
    case RETRO_ENVIRONMENT_SET_ROTATION: {
        // juegos de arcade verticales: el monitor iba girado dentro del mueble (las líneas quedan verticales)
        if (!data) return false;
        gRot = (int)(*(const unsigned*)data & 3); logf("Pantalla girada %d × 90°\n", gRot); return true; }
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        auto v = (retro_variable*)data;
        if (!v || !v->key) return false;
        // Los filtros propios de los núcleos quedan apagados: la mezcla la hace nuestra cadena.
        if (!strcmp(v->key, "snes9x_hires_blend")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "snes9x_blargg")) { v->value = "disabled"; return true; }
        // Atari 2600 (Stella): sin su filtro NTSC (la señal la generamos nosotros) y sin su mezcla de cuadros
        // "fósforo": el P22 se apaga en milisegundos, no mezcla un cuadro con el siguiente
        if (!strcmp(v->key, "stella_filter")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "stella_phosphor")) { v->value = "off"; return true; }
        if (!strcmp(v->key, "stella_palette")) { v->value = "standard"; return true; }
        // PC Engine: la paleta RGB del chip de video (la señal compuesta la hacemos nosotros)
        if (!strcmp(v->key, "pce_fast_palette")) { v->value = "RGB"; return true; }
        // Commodore 64 (VICE): modelo NTSC, sin su filtro de video, sin recorte de bordes y sin barra de estado
        if (!strcmp(v->key, "vice_c64_model")) { v->value = "C64 NTSC auto"; return true; }
        if (!strcmp(v->key, "vice_vicii_filter")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "vice_crop")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "vice_statusbar_startup")) { v->value = "disabled"; return true; }
        // Dreamcast (Flycast): resolución nativa y el cable de tele que corresponde (480i en compuesto y S-Video)
        if (!strcmp(v->key, "reicast_internal_resolution")) { v->value = "640x480"; return true; }
        if (!strcmp(v->key, "reicast_cable_type")) { v->value = cfg.cable == 2 ? "TV (RGB)" : "TV (Composite)"; return true; }
        if (!strcmp(v->key, "reicast_texture_filtering")) { v->value = "0"; return true; }
        if (!strcmp(v->key, "reicast_anisotropic_filtering")) { v->value = "off"; return true; }
        // VMU del mando 1 en la carpeta de partidas, una por juego (versión 101). Por defecto Flycast la deja en la carpeta
        // de sistema, compartida, y ahí la segunda copia del adelanto de cuadros escribiría en la misma tarjeta
        if (!strcmp(v->key, "reicast_per_content_vmus")) { v->value = "VMU A1"; return true; }
        // 32X (PicoDrive): mando de 6 botones (versión 102). PicoDrive no usa el tipo de mando que le da el programa: lo
        // fija esta opción, de 3 botones por defecto, y Virtua Fighter o Mortal Kombat II piden 6. Los juegos de 3 botones
        // lo leen igual (el mando de 6 se identifica y se comporta como uno de 3 si el juego no lo pregunta)
        if (!strcmp(v->key, "picodrive_input1") || !strcmp(v->key, "picodrive_input2")) { v->value = "6 button pad"; return true; }
        if (!strcmp(v->key, "dosbox_pure_aspect_correction")) { v->value = "false"; return true; }
        if (!strcmp(v->key, "dosbox_pure_force60fps")) { v->value = "false"; return true; }
        // DOS (compilación 116): con la velocidad automática, DOSBox Pure corre "lo más rápido posible" en los juegos
        // exigentes (DOOM) y por defecto se queda con el 100 % de cada cuadro (5 a 17 ms a 70 Hz). DOS se emula en el
        // hilo de la ventana (su teclado y su ratón entran por ahí), así que la presentación se quedaba sin tiempo:
        // 50 a 100 presentaciones por segundo y tirones de 50 a 65 ms (registro de la 115 con DOOM II). Con el 60 %
        // queda tiempo para la cadena y la pantalla; la CPU emulada sigue siendo muchas veces más rápida que la de 1994.
        if (!strcmp(v->key, "dosbox_pure_cycle_limit")) { v->value = "0.6"; return true; }
        // Con el monitor CGA por compuesto, DOSBox emula la tarjeta CGA y entrega los píxeles crudos:
        // la señal compuesta la generamos nosotros (su propio compuesto queda apagado)
        if (!strcmp(v->key, "dosbox_pure_machine")) { v->value = pcMachine(gPcMon); return true; }
        if (!strcmp(v->key, "dosbox_pure_cga")) { v->value = "early_off"; return true; }
        if (!strcmp(v->key, "dosbox_pure_svga")) { v->value = SVGA_KEYS[gSvgaNow >= 0 ? gSvgaNow : gDosSvga]; return true; }
        // PS1: el DualShock real enciende en modo digital; los juegos compatibles lo pasan a analógico.
        // Sin esto Beetle lo deja siempre en analógico y muchos juegos no responden al mando.
        // L1 + R1 + Select alterna el modo a mano, como el botón ANALOG del mando original.
        if (!strcmp(v->key, "beetle_psx_analog_toggle")) { v->value = "enabled"; return true; }
        // PS1: resolución interna (la consola dibuja X veces más fino; el promedio vuelve al píxel nativo)
        if (!strcmp(v->key, "beetle_psx_internal_resolution")) { int x = psxScaleCfg(); v->value = x == 4 ? "4x" : x == 2 ? "2x" : "1x(native)"; return true; }
        // el tramado de 4×4 se aplica siempre a escala nativa: con la tele de siempre, cada bloque de subpíxeles
        // lleva el mismo valor y el promedio lo conserva (a escala interna, el promedio lo borraba)
        if (!strcmp(v->key, "beetle_psx_dither_mode")) { v->value = "1x(native)"; return true; }
        // 480i como la tele: cada campo en su momento, en su posición, con el haz del alto de una línea del campo
        if (!strcmp(v->key, "beetle_psx_deinterlacer")) { v->value = ilaceCfg(SYS_PS1) ? "bob_offset" : "weave"; return true; }
        if (!strcmp(v->key, "parallel-n64-angrylion-deinterlace")) { v->value = ilaceCfg(SYS_N64) ? "bob" : "weave"; return true; }
        if (!strcmp(v->key, "pcsx2_deinterlace_mode")) { v->value = ilaceCfg(SYS_PS2) ? "Bob TFF" : "Weave TFF"; return true; }
        // N64 (ParaLLEl-N64): Angrylion, por software y el más fiel (incluye el filtro VI de la consola),
        // RSP de bajo nivel con compilador al vuelo, y la resolución interna elegida
        if (!strcmp(v->key, "parallel-n64-gfxplugin")) { v->value = "angrylion"; return true; }
        // PS2 (LRPS2): renderizador Direct3D 11 (el de este programa) y resolución interna elegida (al cargar)
        if (!strcmp(v->key, "pcsx2_renderer")) { v->value = "D3D11"; return true; }
        // GameCube (Dolphin): por la tarjeta (Direct3D 11, el de este programa); Saturn: sin recorte de los bordes
        // laterales para que el ancho sea el de su modo (320, 352, 640 o 704)
        if (!strcmp(v->key, "dolphin_renderer")) { v->value = "Hardware"; return true; }
        if (!strcmp(v->key, "beetle_saturn_horizontal_overscan")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "pcsx2_dithering")) { v->value = "Unscaled"; return true; }   // tramado a escala nativa
        if (!strcmp(v->key, "pcsx2_upscale_multiplier")) { int x = scaleCfg(SYS_PS2); v->value = x == 4 ? "4x" : x == 2 ? "2x" : "1x (Native)"; return true; }
        if (!strcmp(v->key, "parallel-n64-rspplugin")) { v->value = "parallel"; return true; }
        // Angrylion con sincronización alta entre la emulación y sus hilos de dibujo: con la baja (la de fábrica),
        // al abrir el menú de Zelda OoT el juego lee el dibujo de Link a medio hacer (ruido en el recuadro) y el
        // núcleo llegó a quedarse colgado
        if (!strcmp(v->key, "parallel-n64-angrylion-sync")) { v->value = "High"; return true; }
        if (!strcmp(v->key, "parallel-n64-upscaling")) { int x = scaleCfg(SYS_N64); v->value = x == 4 ? "4x" : x == 2 ? "2x" : "1x"; return true; }
        if (!strcmp(v->key, "mupen64plus-rdp-plugin")) { v->value = "angrylion"; return true; }
        if (!strcmp(v->key, "mupen64plus-rsp-plugin")) { v->value = "parallel"; return true; }
        if (!strcmp(v->key, "mupen64plus-angrylion-vioverlay")) { v->value = "Filtered"; return true; }
        if (!strcmp(v->key, "mupen64plus-angrylion-multithread")) { v->value = "all threads"; return true; }
        // Mega Drive (Genesis Plus GX): sin sus filtros de imagen; con los bordes completos, como salían por el
        // cable (el sobrebarrido de la tele los tapa en parte); el modo entrelazado de 448 líneas, un campo por vez
        if (!strcmp(v->key, "genesis_plus_gx_blargg_ntsc_filter")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "genesis_plus_gx_lcd_filter")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "genesis_plus_gx_overscan")) { v->value = "full"; return true; }
        if (!strcmp(v->key, "genesis_plus_gx_left_border")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "genesis_plus_gx_render")) { v->value = "single field"; return true; }
        // NES (FCEUmm): paleta en crudo. El núcleo entrega el número de color de la consola (tono, nivel y
        // énfasis) y la señal compuesta la generamos aquí con los voltajes medidos del chip de video (2C02)
        if (!strcmp(v->key, "fceumm_palette")) { v->value = "raw"; return true; }
        if (!strcmp(v->key, "fceumm_ntsc_filter")) { v->value = "disabled"; return true; }
        if (!strcmp(v->key, "fceumm_overscan")) { v->value = "disabled"; return true; }
        if (!strncmp(v->key, "fceumm_overscan_", 16)) { v->value = "0"; return true; }
        // Todo lo demás: el valor por defecto que declaró el propio núcleo (como hace RetroArch).
        // Sin esto, por ejemplo, la sensibilidad de la palanca de N64 quedaba en 0 % y no se movía.
        for (auto& o : gOptDef) if (o.first == v->key) {
            v->value = o.second.c_str();
            static std::vector<std::string> seen; bool first = true; for (auto& k : seen) if (k == o.first) { first = false; break; }
            if (first) { seen.push_back(o.first); logf("Opción del núcleo %s = %s (por defecto)\n", o.first.c_str(), o.second.c_str()); }
            return true;
        }
        logf("Opción del núcleo %s sin valor declarado\n", v->key);
        v->value = nullptr; return false;
    }
    // Declaraciones de opciones de los núcleos: se guarda el valor por defecto de cada una
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *(unsigned*)data = 2; return true;
    // render por hardware: solo Direct3D 11 (el que usa este programa)
    case RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER: *(unsigned*)data = RETRO_HW_CONTEXT_D3D11; return true;
    case RETRO_ENVIRONMENT_SET_HW_RENDER: {
        auto h = (retro_hw_render_callback*)data; if (!h) return false;
        if (h->context_type != RETRO_HW_CONTEXT_D3D11) { logf("El núcleo pidió render por hardware %d (solo hay Direct3D 11)\n", (int)h->context_type); return false; }
        gHw = *h; gHwCore = true; logf("Render por hardware: Direct3D 11\n");
        return true;
    }
    case RETRO_ENVIRONMENT_GET_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_SUPPORT & ~RETRO_ENVIRONMENT_EXPERIMENTAL: {
        auto p = (HwNegoD3D11*)data;
        if (p->interface_type == RETRO_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_D3D11) { p->interface_version = 1; return true; }
        p->interface_version = 0; return true;
    }
    case RETRO_ENVIRONMENT_SET_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE & ~RETRO_ENVIRONMENT_EXPERIMENTAL: {
        auto p = (const HwNegoD3D11*)data;
        if (p && p->interface_type == RETRO_HW_RENDER_CONTEXT_NEGOTIATION_INTERFACE_D3D11) { gHwVersion = p->max_render_interface_version >= 2 ? 2 : 1; logf("Interfaz D3D11 versión %u\n", gHwVersion); return true; }
        return false;
    }
    case RETRO_ENVIRONMENT_GET_HW_RENDER_INTERFACE & ~RETRO_ENVIRONMENT_EXPERIMENTAL: {
        if (!gHwCore) return false;
        gHwIface = {}; gHwIface.interface_type = RETRO_HW_RENDER_INTERFACE_D3D11; gHwIface.interface_version = gHwVersion; gHwIface.handle = &gHwIface;
        gHwIface.device = dev; gHwIface.context = ctx; gHwIface.featureLevel = dev->GetFeatureLevel(); gHwIface.D3DCompile = D3DCompile;
        if (gHwVersion >= 2) { gHwIface.lock_context = hwLock; gHwIface.unlock_context = hwUnlock; gHwIface.set_texture = hwSetTex;
                               gHwIface.get_sync_index = hwSyncIndex; gHwIface.get_sync_index_mask = hwSyncMask; gHwIface.wait_sync_index = hwWaitSync; }
        *(const void**)data = &gHwIface; return true;
    }
    case RETRO_ENVIRONMENT_SET_VARIABLES: {
        for (auto v = (const retro_variable*)data; v && v->key; v++) {
            // formato: "Descripción; valor1|valor2|..." (el primero es el valor por defecto)
            const char* p = v->value ? strstr(v->value, "; ") : nullptr; if (!p) continue; p += 2;
            const char* e = strchr(p, '|'); optDefault(v->key, std::string(p, e ? e - p : strlen(p)));
        }
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS:
        for (auto d = (const retro_core_option_definition*)data; d && d->key; d++) optDefault(d->key, d->default_value ? d->default_value : d->values[0].value ? d->values[0].value : "");
        return true;
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_INTL: {
        auto in = (const retro_core_options_intl*)data;
        for (auto d = in ? in->us : nullptr; d && d->key; d++) optDefault(d->key, d->default_value ? d->default_value : d->values[0].value ? d->values[0].value : "");
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2: case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2_INTL: {
        const retro_core_options_v2* o = cmd == RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2 ? (const retro_core_options_v2*)data
                                       : (data ? ((const retro_core_options_v2_intl*)data)->us : nullptr);
        for (auto d = o ? o->definitions : nullptr; d && d->key; d++) optDefault(d->key, d->default_value ? d->default_value : d->values[0].value ? d->values[0].value : "");
        return true;
    }
    case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_DISPLAY: return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)data = gVarDirty; gVarDirty = false; return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool*)data = true; return true;
    case RETRO_ENVIRONMENT_GET_FASTFORWARDING: *(bool*)data = false; return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: if (!data) return false; ((retro_log_callback*)data)->log = coreLog; return true;
    case RETRO_ENVIRONMENT_SET_GEOMETRY: if (!data) return false; gAv.geometry = *(const retro_game_geometry*)data; return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: if (!data) return false; gAv = *(const retro_system_av_info*)data; logf("Nuevo ritmo: %.3f c/s, sonido %.0f Hz\n", gAv.timing.fps, gAv.timing.sample_rate); return true;
    case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE: if (data) *(int*)data = 3; return true;
    case RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK: gKbCb = data ? ((const retro_keyboard_callback*)data)->callback : nullptr; return true;
    case RETRO_ENVIRONMENT_SHUTDOWN: gShutdownReq = true; return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE: { auto m = (const retro_message*)data; if (m && m->msg) coreMsg(fromUtf8(m->msg), m->frames * 17); return true; }
    case RETRO_ENVIRONMENT_SET_MESSAGE_EXT: { auto m = (const retro_message_ext*)data; if (m && m->msg && m->target != RETRO_MESSAGE_TARGET_LOG) coreMsg(fromUtf8(m->msg), m->duration ? m->duration : 3000); return true; }
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_PERFORMANCE_LEVEL:
    case RETRO_ENVIRONMENT_SET_SUPPORT_ACHIEVEMENTS:
    case RETRO_ENVIRONMENT_SET_SUBSYSTEM_INFO:
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:
        return true;
    default: return false;
    }
}

// Adelanto de cuadros: los cuadros "del futuro" no suenan, y el cuadro real no se muestra
static volatile bool gSuppressVideo = false, gSuppressAudio = false;
static void RETRO_CALLCONV videoCb(const void* data, unsigned w, unsigned h, size_t pitch) {
    if (gSuppressVideo) return;
    if (!data) { if (gRecOn && !gSlowMo) recDup(); return; } // cuadro repetido
    if (data == RETRO_HW_FRAME_BUFFER_VALID) { hwTakeFrame(w, h); return; }
    // con render por Direct3D 11, algunos núcleos pasan la vista de su textura en lugar de píxeles (como en RetroArch)
    if (gHwCore && data) { hwTakeFrame(w, h, (ID3D11ShaderResourceView*)data); return; }
    gHwFrame = false;
    if (w > FMAXW) w = FMAXW; if (h > FMAXH) h = FMAXH;
    if (gFrame.size() < (size_t)FMAXW * h) gFrame.resize((size_t)FMAXW * h);
    gFW = w; gFH = h;
    for (unsigned y = 0; y < h; y++) {
        const uint8_t* row = (const uint8_t*)data + y * pitch;
        uint32_t* out = &gFrame[(size_t)y * FMAXW];
        if (gFmt == RETRO_PIXEL_FORMAT_XRGB8888) {
            const uint32_t* p = (const uint32_t*)row;
            for (unsigned x = 0; x < w; x++) { uint32_t c = p[x]; out[x] = 0xFF000000u | ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF); }
        } else if (gFmt == RETRO_PIXEL_FORMAT_RGB565) {
            const uint16_t* p = (const uint16_t*)row;
            for (unsigned x = 0; x < w; x++) {
                uint16_t c = p[x]; unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
                r = (r << 3) | (r >> 2); g = (g << 2) | (g >> 4); b = (b << 3) | (b >> 2);
                out[x] = 0xFF000000u | (b << 16) | (g << 8) | r;
            }
        } else {
            const uint16_t* p = (const uint16_t*)row;
            for (unsigned x = 0; x < w; x++) {
                uint16_t c = p[x]; unsigned r = (c >> 10) & 31, g = (c >> 5) & 31, b = c & 31;
                r = (r << 3) | (r >> 2); g = (g << 3) | (g >> 2); b = (b << 3) | (b >> 2);
                out[x] = 0xFF000000u | (b << 16) | (g << 8) | r;
            }
        }
    }
    gNewFrame = true;
    if (gRecOn && !gSlowMo) recVideo(gFrame.data(), w, h, FMAXW);
}
