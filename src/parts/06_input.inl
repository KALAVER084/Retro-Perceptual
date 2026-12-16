// Retro Perceptual: mandos (SDL), teclado y ratón.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ controles: mandos (SDL), teclado y ratón
static HWND gWnd = nullptr;
// Ajustes de mandos (sección [mandos] de ajustes.ini)
static const wchar_t* DOSPAD_NAMES[6] = { L"Automático (según el juego; si no, teclado)", L"Teclado (flechas, Ctrl, Alt, Espacio…)",
    L"Joystick de DOS de 2 botones", L"Gravis GamePad de 4 botones", L"Ratón con la palanca izquierda", L"ThrustMaster (simuladores de vuelo)" };
static unsigned dosPadDevice(int port) {
    // subtipos de DOSBox Pure: 0 teclado genérico, 1 ratón palanca izq., 3 Gravis, 4/5 joystick 1/2, 6 ThrustMaster
    switch (gDosPad) {
    case 1: return RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 0);
    case 2: return RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, port ? 5 : 4);
    case 3: return port ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 3);
    case 4: return port ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 1);
    case 5: return port ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD, 6);
    default: return RETRO_DEVICE_JOYPAD;            // el asignador de DOSBox Pure (usa su base de datos de juegos)
    }
}
// Zona muerta radial y reescalado: fuera de la zona muerta el recorrido vuelve a empezar en 0, y el
// resultado queda en ±32767 (rango simétrico de libretro). SDL entrega -32768 a fondo y DOSBox Pure,
// al invertir ese valor en 16 bits, lo convertía en "palanca suelta".
static void deadzone(int16_t x, int16_t y, int16_t& ox, int16_t& oy) {
    float fx = x / 32767.0f, fy = y / 32767.0f, m = sqrtf(fx * fx + fy * fy);
    if (m <= gDead || m <= 0) { ox = oy = 0; return; }
    float k = std::min((m - gDead) / (1.0f - gDead), 1.0f) / m;
    ox = (int16_t)std::clamp(lroundf(fx * k * 32767.0f), -32767L, 32767L);
    oy = (int16_t)std::clamp(lroundf(fy * k * 32767.0f), -32767L, 32767L);
}
struct Pad { SDL_GameController* gc = nullptr; SDL_JoystickID id = -1; uint16_t btn = 0; int16_t ax[4] = {}; };
static Pad gPads[2];
static bool gSdlOk = false;
static void padsOpen(int devIndex) {
    if (!SDL_IsGameController(devIndex)) return;
    SDL_JoystickID jid = SDL_JoystickGetDeviceInstanceID(devIndex);
    for (auto& p : gPads) if (p.gc && p.id == jid) return;
    for (auto& p : gPads) if (!p.gc) {
        p.gc = SDL_GameControllerOpen(devIndex);
        if (p.gc) { p.id = jid; logf("Mando conectado: %s\n", SDL_GameControllerName(p.gc)); }
        return;
    }
}
static void padsEvents() {
    if (!gSdlOk) return;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_CONTROLLERDEVICEADDED) padsOpen(e.cdevice.which);
        else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
            for (auto& p : gPads) if (p.gc && p.id == e.cdevice.which) { logf("Mando desconectado\n"); SDL_GameControllerClose(p.gc); p = Pad(); }
        }
    }
}
static bool keyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static uint16_t gPadState[2] = { 0, 0 };
static int16_t gAxis[2][4] = {};
static int16_t gTrig[2][2] = {};   // gatillos analógicos (L2, R2), 0 a 32767
// Atajos desde el mando: con el botón central (PS, Xbox, Home) apretado, otro botón pide una acción. Se anotan aquí
// (la lectura del mando puede ocurrir dentro de un cuadro del núcleo) y el bucle principal las hace después.
enum { PC_SAVE = 1, PC_LOAD = 2, PC_SLOTUP = 4, PC_SLOTDN = 8, PC_DISC = 16, PC_SHOT = 32, PC_CONT = 64, PC_FULL = 128, PC_SMEXIT = 256, PC_SLOW = 512, PC_PAUSE = 1024, PC_STEP = 2048, PC_REC = 4096, PC_CABLE = 8192 };
static volatile uint32_t gPadBtn[2] = {};   // botones del mando tal cual (bit = botón de SDL), para la cámara lenta
static volatile LONG gPadCmd = 0;

// teclado para el núcleo (posiciones físicas, como un teclado de PC de EE. UU.)
static bool gKeys[RETROK_LAST] = {};
static unsigned scToRetro(UINT sc, bool ext, WPARAM vk) {
    if (vk == VK_PAUSE) return RETROK_PAUSE;
    if (vk == VK_NUMLOCK) return RETROK_NUMLOCK;
    if (ext) {
        switch (sc) {
        case 0x1C: return RETROK_KP_ENTER; case 0x1D: return RETROK_RCTRL; case 0x35: return RETROK_KP_DIVIDE;
        case 0x37: return RETROK_PRINT; case 0x38: return RETROK_RALT; case 0x47: return RETROK_HOME;
        case 0x48: return RETROK_UP; case 0x49: return RETROK_PAGEUP; case 0x4B: return RETROK_LEFT;
        case 0x4D: return RETROK_RIGHT; case 0x4F: return RETROK_END; case 0x50: return RETROK_DOWN;
        case 0x51: return RETROK_PAGEDOWN; case 0x52: return RETROK_INSERT; case 0x53: return RETROK_DELETE;
        case 0x5B: return RETROK_LSUPER; case 0x5C: return RETROK_RSUPER; case 0x5D: return RETROK_MENU;
        }
        return RETROK_UNKNOWN;
    }
    static const unsigned T[0x59] = {
        0, RETROK_ESCAPE, RETROK_1, RETROK_2, RETROK_3, RETROK_4, RETROK_5, RETROK_6, RETROK_7, RETROK_8, RETROK_9, RETROK_0,
        RETROK_MINUS, RETROK_EQUALS, RETROK_BACKSPACE, RETROK_TAB,
        RETROK_q, RETROK_w, RETROK_e, RETROK_r, RETROK_t, RETROK_y, RETROK_u, RETROK_i, RETROK_o, RETROK_p,
        RETROK_LEFTBRACKET, RETROK_RIGHTBRACKET, RETROK_RETURN, RETROK_LCTRL,
        RETROK_a, RETROK_s, RETROK_d, RETROK_f, RETROK_g, RETROK_h, RETROK_j, RETROK_k, RETROK_l,
        RETROK_SEMICOLON, RETROK_QUOTE, RETROK_BACKQUOTE, RETROK_LSHIFT, RETROK_BACKSLASH,
        RETROK_z, RETROK_x, RETROK_c, RETROK_v, RETROK_b, RETROK_n, RETROK_m, RETROK_COMMA, RETROK_PERIOD, RETROK_SLASH,
        RETROK_RSHIFT, RETROK_KP_MULTIPLY, RETROK_LALT, RETROK_SPACE, RETROK_CAPSLOCK,
        RETROK_F1, RETROK_F2, RETROK_F3, RETROK_F4, RETROK_F5, RETROK_F6, RETROK_F7, RETROK_F8, RETROK_F9, RETROK_F10,
        RETROK_NUMLOCK, RETROK_SCROLLOCK,
        RETROK_KP7, RETROK_KP8, RETROK_KP9, RETROK_KP_MINUS, RETROK_KP4, RETROK_KP5, RETROK_KP6, RETROK_KP_PLUS,
        RETROK_KP1, RETROK_KP2, RETROK_KP3, RETROK_KP0, RETROK_KP_PERIOD, 0, 0, RETROK_OEM_102, RETROK_F11, RETROK_F12 };
    return sc < 0x59 ? T[sc] : RETROK_UNKNOWN;
}
static uint16_t kbMods() {
    uint16_t m = 0;
    if (gKeys[RETROK_LSHIFT] || gKeys[RETROK_RSHIFT]) m |= RETROKMOD_SHIFT;
    if (gKeys[RETROK_LCTRL] || gKeys[RETROK_RCTRL]) m |= RETROKMOD_CTRL;
    if (gKeys[RETROK_LALT] || gKeys[RETROK_RALT]) m |= RETROKMOD_ALT;
    return m;
}
static void sendKey(unsigned k, bool down) {
    if (!k || k >= RETROK_LAST) return;
    if (gKeys[k] == down && down) { if (gKbCb) gKbCb(true, k, 0, kbMods()); return; } // repetición
    gKeys[k] = down;
    if (gKbCb) gKbCb(down, k, 0, kbMods());
}
static void releaseAllKeys() { for (unsigned k = 1; k < RETROK_LAST; k++) if (gKeys[k]) sendKey(k, false); }

// ratón (entrada directa) — solo con el ratón capturado
static bool gMouseCap = false;
static long gMAccX = 0, gMAccY = 0, gMX = 0, gMY = 0; static int gMWheelAcc = 0, gMWheel = 0;
static bool gMBtn[3] = {};
static void mouseCapture(bool on) {
    if (on == gMouseCap) return;
    gMouseCap = on;
    if (on) {
        RECT r; GetClientRect(gWnd, &r); MapWindowPoints(gWnd, nullptr, (POINT*)&r, 2); ClipCursor(&r);
        while (ShowCursor(FALSE) >= 0) {}
    } else {
        ClipCursor(nullptr); while (ShowCursor(TRUE) < 0) {}
        gMBtn[0] = gMBtn[1] = gMBtn[2] = false;
    }
}

static double gInputT = 0, gLatMs = 0;   // momento en que se leyó la entrada del cuadro; retraso medido del programa
static double qpcMs();
static void sampleInput() {
    gInputT = qpcMs();
    gPadState[0] = gPadState[1] = 0; memset(gAxis, 0, sizeof(gAxis)); memset(gTrig, 0, sizeof(gTrig));
    bool fg = GetForegroundWindow() == gWnd;
    if (fg && isTV(gSys)) {
        auto set = [](int id, bool v) { if (v) gPadState[0] |= (1 << id); };
        bool knob = keyDown(VK_CONTROL);   // Ctrl+flechas mueven las perillas de brillo y contraste, no al jugador
        set(RETRO_DEVICE_ID_JOYPAD_UP, keyDown(VK_UP) && !knob); set(RETRO_DEVICE_ID_JOYPAD_DOWN, keyDown(VK_DOWN) && !knob);
        set(RETRO_DEVICE_ID_JOYPAD_LEFT, keyDown(VK_LEFT) && !knob); set(RETRO_DEVICE_ID_JOYPAD_RIGHT, keyDown(VK_RIGHT) && !knob);
        set(RETRO_DEVICE_ID_JOYPAD_B, keyDown('Z')); set(RETRO_DEVICE_ID_JOYPAD_A, keyDown('X'));
        set(RETRO_DEVICE_ID_JOYPAD_Y, keyDown('A')); set(RETRO_DEVICE_ID_JOYPAD_X, keyDown('S'));
        set(RETRO_DEVICE_ID_JOYPAD_L, keyDown('Q')); set(RETRO_DEVICE_ID_JOYPAD_R, keyDown('W'));
        set(RETRO_DEVICE_ID_JOYPAD_START, keyDown(VK_RETURN)); set(RETRO_DEVICE_ID_JOYPAD_SELECT, keyDown(VK_RSHIFT) || keyDown(VK_BACK));
    }
    if (gSdlOk) {
        SDL_GameControllerUpdate();
        for (int i = 0; i < 2; i++) {
            SDL_GameController* g = gPads[i].gc; if (!g) continue;
            uint16_t& p = gPadState[i];
            auto b = [g](SDL_GameControllerButton x) { return SDL_GameControllerGetButton(g, x) != 0; };
            auto a = [g](SDL_GameControllerAxis x) { return SDL_GameControllerGetAxis(g, x); };
            auto set = [&](int id, bool v) { if (v) p |= (1 << id); };
            const int T = 12000; int16_t lx, ly, rx, ry;
            deadzone(a(SDL_CONTROLLER_AXIS_LEFTX), a(SDL_CONTROLLER_AXIS_LEFTY), lx, ly);
            deadzone(a(SDL_CONTROLLER_AXIS_RIGHTX), a(SDL_CONTROLLER_AXIS_RIGHTY), rx, ry);
            bool lt = a(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000, rt = a(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
            gTrig[i][0] = (int16_t)std::max(0, (int)a(SDL_CONTROLLER_AXIS_TRIGGERLEFT));
            gTrig[i][1] = (int16_t)std::max(0, (int)a(SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
            // Posiciones físicas: abajo = B, derecha = A, izquierda = Y, arriba = X (cruz/círculo/cuadrado/triángulo en PlayStation)
            set(RETRO_DEVICE_ID_JOYPAD_B, b(SDL_CONTROLLER_BUTTON_A)); set(RETRO_DEVICE_ID_JOYPAD_A, b(SDL_CONTROLLER_BUTTON_B));
            set(RETRO_DEVICE_ID_JOYPAD_Y, b(SDL_CONTROLLER_BUTTON_X)); set(RETRO_DEVICE_ID_JOYPAD_X, b(SDL_CONTROLLER_BUTTON_Y));
            set(RETRO_DEVICE_ID_JOYPAD_START, b(SDL_CONTROLLER_BUTTON_START));
            set(RETRO_DEVICE_ID_JOYPAD_SELECT, b(SDL_CONTROLLER_BUTTON_BACK) || b(SDL_CONTROLLER_BUTTON_TOUCHPAD));
            bool analogDpad = gStickDpad[gSys] != 0;
            set(RETRO_DEVICE_ID_JOYPAD_UP, b(SDL_CONTROLLER_BUTTON_DPAD_UP) || (analogDpad && ly < -T));
            set(RETRO_DEVICE_ID_JOYPAD_DOWN, b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (analogDpad && ly > T));
            set(RETRO_DEVICE_ID_JOYPAD_LEFT, b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (analogDpad && lx < -T));
            set(RETRO_DEVICE_ID_JOYPAD_RIGHT, b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (analogDpad && lx > T));
            if (gSys == SYS_SNES) {
                set(RETRO_DEVICE_ID_JOYPAD_L, b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || lt);
                set(RETRO_DEVICE_ID_JOYPAD_R, b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || rt);
            } else {
                set(RETRO_DEVICE_ID_JOYPAD_L, b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER));
                set(RETRO_DEVICE_ID_JOYPAD_R, b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
                set(RETRO_DEVICE_ID_JOYPAD_L2, lt); set(RETRO_DEVICE_ID_JOYPAD_R2, rt);
                set(RETRO_DEVICE_ID_JOYPAD_L3, b(SDL_CONTROLLER_BUTTON_LEFTSTICK));
                set(RETRO_DEVICE_ID_JOYPAD_R3, b(SDL_CONTROLLER_BUTTON_RIGHTSTICK));
                gAxis[i][0] = lx; gAxis[i][1] = ly;
                gAxis[i][2] = rx; gAxis[i][3] = ry;
            }
            // botón central + otro: atajo; mientras está apretado, el juego no recibe nada de este mando
            static uint32_t prevCombo[2] = {};
            uint32_t cur = (b(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) ? PC_SAVE : 0) | (b(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ? PC_LOAD : 0) |
                           (b(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ? PC_SLOTUP : 0) | (b(SDL_CONTROLLER_BUTTON_DPAD_LEFT) ? PC_SLOTDN : 0) |
                           (b(SDL_CONTROLLER_BUTTON_Y) ? PC_DISC : 0) | (b(SDL_CONTROLLER_BUTTON_X) ? PC_SHOT : 0) |
                           (b(SDL_CONTROLLER_BUTTON_START) ? PC_CONT : 0) | (b(SDL_CONTROLLER_BUTTON_BACK) ? PC_FULL : 0) |
                           (b(SDL_CONTROLLER_BUTTON_B) ? PC_SLOW : 0) | (b(SDL_CONTROLLER_BUTTON_A) ? PC_PAUSE : 0) |
                           (b(SDL_CONTROLLER_BUTTON_DPAD_DOWN) ? PC_STEP : 0) | (b(SDL_CONTROLLER_BUTTON_DPAD_UP) ? PC_REC : 0) |
                           (SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000 ? PC_CABLE : 0);
            {   uint32_t raw = 0; for (int k = 0; k < SDL_CONTROLLER_BUTTON_MAX && k < 32; k++) if (b((SDL_GameControllerButton)k)) raw |= 1u << k;
                gPadBtn[i] = raw; }
            if (b(SDL_CONTROLLER_BUTTON_GUIDE)) {
                uint32_t pressed = cur & ~prevCombo[i];
                if (pressed) InterlockedOr(&gPadCmd, (LONG)pressed);
                p = 0; gAxis[i][0] = gAxis[i][1] = gAxis[i][2] = gAxis[i][3] = 0; gTrig[i][0] = gTrig[i][1] = 0;
            }
            prevCombo[i] = cur;   // lo que ya estaba apretado antes del botón central no cuenta
            // cámara lenta del haz: Start la cierra. Ese Start no le llega al juego (pausaría al volver) hasta soltarlo
            static bool startPrev[2] = {}, startEat[2] = {};
            bool stB = b(SDL_CONTROLLER_BUTTON_START);
            if (gSlowMo && stB && !startPrev[i] && !b(SDL_CONTROLLER_BUTTON_GUIDE)) { InterlockedOr(&gPadCmd, (LONG)PC_SMEXIT); startEat[i] = true; }
            if (!stB) startEat[i] = false;
            if (startEat[i]) p &= (uint16_t)~(1u << RETRO_DEVICE_ID_JOYPAD_START);
            startPrev[i] = stB;
        }
    }
    gMX = gMAccX; gMY = gMAccY; gMAccX = gMAccY = 0; gMWheel = gMWheelAcc; gMWheelAcc = 0;
}
// Con el hilo de emulación, la entrada se toma en el hilo principal justo antes de emular (SDL y el
// teclado de Windows pertenecen a ese hilo); el núcleo solo lee la foto ya tomada.
static bool gThreaded = false;
static void RETRO_CALLCONV inputPollCb() { if (!gThreaded) sampleInput(); }
static int16_t RETRO_CALLCONV inputStateCb(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (gSlowMo) return 0;   // cámara lenta: el juego avanza, pero sin mandos (los controles son de la cámara lenta)
    device &= RETRO_DEVICE_MASK;
    if (device == RETRO_DEVICE_KEYBOARD) return id < RETROK_LAST ? gKeys[id] : 0;
    if (port > 1) return 0;
    if (device == RETRO_DEVICE_JOYPAD) {
        if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return (int16_t)gPadState[port];
        return id < 16 ? (gPadState[port] >> id) & 1 : 0;
    }
    if (device == RETRO_DEVICE_ANALOG) {
        if (index == RETRO_DEVICE_INDEX_ANALOG_LEFT && id < 2) return gAxis[port][id];
        if (index == RETRO_DEVICE_INDEX_ANALOG_RIGHT && id < 2) return gAxis[port][2 + id];
        if (index == RETRO_DEVICE_INDEX_ANALOG_BUTTON) {   // botones analógicos (gatillos de la GameCube)
            if (id == RETRO_DEVICE_ID_JOYPAD_L2) return gTrig[port][0];
            if (id == RETRO_DEVICE_ID_JOYPAD_R2) return gTrig[port][1];
            return id < 16 && ((gPadState[port] >> id) & 1) ? 32767 : 0;
        }
        return 0;
    }
    if (device == RETRO_DEVICE_MOUSE && port == 0 && gMouseCap) {
        switch (id) {
        case RETRO_DEVICE_ID_MOUSE_X: return (int16_t)gMX;
        case RETRO_DEVICE_ID_MOUSE_Y: return (int16_t)gMY;
        case RETRO_DEVICE_ID_MOUSE_LEFT: return gMBtn[0];
        case RETRO_DEVICE_ID_MOUSE_RIGHT: return gMBtn[1];
        case RETRO_DEVICE_ID_MOUSE_MIDDLE: return gMBtn[2];
        case RETRO_DEVICE_ID_MOUSE_WHEELUP: return gMWheel > 0;
        case RETRO_DEVICE_ID_MOUSE_WHEELDOWN: return gMWheel < 0;
        }
    }
    return 0;
}
