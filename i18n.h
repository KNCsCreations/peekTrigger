#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <string>

struct LangPack {
    const wchar_t* code;
    const wchar_t* nativeName;

    const wchar_t* appName;
    const wchar_t* settingsTitle;

    const wchar_t* tabPreview;
    const wchar_t* tabSettings;

    const wchar_t* stateShown;
    const wchar_t* stateHidden;

    const wchar_t* balloonReadyTitle;
    const wchar_t* balloonReadyFmt;      // (%ls hotkey)
    const wchar_t* balloonHotkeyBusyFmt; // (%ls hotkey)

    const wchar_t* menuShowFmt;          // (%ls hotkey)
    const wchar_t* menuHideFmt;          // (%ls hotkey)
    const wchar_t* menuSourceMonitor;
    const wchar_t* menuPreviewSize;
    const wchar_t* menuWidthPxFmt;       // (%d width)
    const wchar_t* menuClickThrough;
    const wchar_t* menuAlwaysOnTop;
    const wchar_t* menuResetPosition;
    const wchar_t* menuSettings;
    const wchar_t* menuExit;

    const wchar_t* monPrimaryFmt;        // (%d index, %d w, %d h)
    const wchar_t* monSecondaryPosFmt;   // (%d index, %d w, %d h, %ls pos)
    const wchar_t* monSecondaryFmt;      // (%d index, %d w, %d h)
    const wchar_t* posLeft;
    const wchar_t* posRight;
    const wchar_t* posTop;
    const wchar_t* posBottom;

    const wchar_t* lblSourceMonitor;
    const wchar_t* btnRefresh;
    const wchar_t* lblDisplayOn;
    const wchar_t* optPrimaryMon;
    const wchar_t* optCursorMon;
    const wchar_t* optSpecificPrefix;
    const wchar_t* lblHotkey;
    const wchar_t* btnDefault;
    const wchar_t* hkPrompt;
    const wchar_t* hkNeedMod;
    const wchar_t* hkUnset;
    const wchar_t* lblWidth;
    const wchar_t* lblOpacity;
    const wchar_t* lblMargin;
    const wchar_t* lblFps;

    const wchar_t* lblLanguage;
    const wchar_t* chkTopmost;
    const wchar_t* chkClickThrough;
    const wchar_t* chkShowCursor;
    const wchar_t* chkExcludeCap;
    const wchar_t* chkAutostart;

    const wchar_t* backendIdle;
    const wchar_t* backendDxgi;
    const wchar_t* backendGdi;
    const wchar_t* backendError;
    const wchar_t* backendConnecting;
    const wchar_t* statusActiveFmt;      // (%ls backend, %ls hotkey)
    const wchar_t* statusBusyFmt;        // (%ls backend, %ls hotkey)

    const wchar_t* btnShowPreview;
    const wchar_t* btnHidePreview;
    const wchar_t* btnSave;
    const wchar_t* btnClose;
    const wchar_t* msgHotkeyBusy;
};

static const LangPack kLanguages[] = {
    // 0: English (default)
    {
        L"en", L"English",
        L"peekTrigger", L"peekTrigger – Settings",
        L"Preview", L"Settings",
        L"Shown", L"Hidden",
        L"peekTrigger ready",
        L"Running in the system tray. Press %ls to toggle the preview, or right-click for Settings.",
        L"Hotkey %ls is already in use. Open Settings to choose a different one.",
        L"Show preview (%ls)", L"Hide preview (%ls)",
        L"Source monitor", L"Preview size", L"%d px width",
        L"Click-through mode", L"Always on top", L"Reset position (bottom-right)",
        L"Settings...", L"Exit",
        L"Monitor %d – %d×%d (primary)",
        L"Monitor %d – %d×%d (secondary, %ls)",
        L"Monitor %d – %d×%d (secondary)",
        L"left", L"right", L"top", L"bottom",
        L"Source monitor:", L"Refresh",
        L"Display preview on:", L"Primary monitor", L"Monitor under cursor", L"Specific: ",
        L"Global hotkey:", L"Default",
        L"Press new hotkey...", L"Add Ctrl, Alt, Shift, or Win!", L"Not set",
        L"Preview width:", L"Opacity:", L"Corner margin (px):", L"FPS limit:",
        L"Language:",
        L"Always on top (above other windows)",
        L"Click-through preview (clicks pass to windows/games underneath)",
        L"Show mouse cursor inside preview",
        L"Exclude preview from capture (prevent mirror loop)",
        L"Start automatically with Windows",
        L"Idle (0% CPU/GPU)", L"DXGI GPU (running)", L"GDI fallback (running)",
        L"Capture error", L"Connecting...",
        L"Preview: %ls  •  Hotkey: %ls (active)",
        L"Preview: %ls  •  WARNING: Hotkey %ls is used by another app!",
        L"Show preview", L"Hide preview", L"Save", L"Close",
        L"The selected hotkey could not be registered because another app is already using it.\nPlease try a different combination (e.g. Ctrl + Alt + N or Ctrl + Shift + F9)."
    },
    // 1: Czech
    {
        L"cs", L"Čeština",
        L"peekTrigger", L"peekTrigger – Nastavení",
        L"Náhled", L"Nastavení",
        L"Zobrazeno", L"Skryto",
        L"peekTrigger připraven",
        L"Běží v liště. Stiskni %ls pro zobrazení náhledu, nebo klikni pravým tlačítkem pro Nastavení.",
        L"Zkratka %ls je obsazená. Otevři Nastavení a vyber jinou.",
        L"Zobrazit náhled (%ls)", L"Skrýt náhled (%ls)",
        L"Sledovaný monitor", L"Velikost náhledu", L"%d px šířka",
        L"Klikání skrz náhled", L"Vždy navrchu", L"Obnovit pozici (pravý dolní roh)",
        L"Nastavení...", L"Ukončit",
        L"Monitor %d – %d×%d (hlavní)",
        L"Monitor %d – %d×%d (vedlejší, %ls)",
        L"Monitor %d – %d×%d (vedlejší)",
        L"vlevo", L"vpravo", L"nahoře", L"dole",
        L"Sledovaný monitor:", L"Obnovit",
        L"Zobrazovat náhled na:", L"Hlavní monitor", L"Monitor pod kurzorem myši", L"Konkrétní: ",
        L"Klávesová zkratka:", L"Výchozí",
        L"Stiskni novou zkratku...", L"Přidej Ctrl, Alt, Shift nebo Win!", L"Nenastaveno",
        L"Šířka náhledu:", L"Průhlednost:", L"Odsazení od rohu (px):", L"FPS limit:",
        L"Jazyk:",
        L"Vždy navrchu (přes ostatní okna)",
        L"Klikání skrz náhled (myš projde do okna pod ním, např. do hry)",
        L"Zobrazit kurzor myši uvnitř náhledu",
        L"Skrýt náhled před snímáním (žádná nekonečná smyčka)",
        L"Spustit automaticky po přihlášení do Windows",
        L"Neaktivní (0 % CPU/GPU)", L"DXGI GPU (běží)", L"GDI záloha (běží)",
        L"Chyba snímání", L"Připojuji...",
        L"Náhled: %ls  •  Zkratka: %ls (aktivní)",
        L"Náhled: %ls  •  POZOR: Zkratka %ls je obsazená jinou aplikací!",
        L"Zobrazit náhled", L"Skrýt náhled", L"Uložit", L"Zavřít",
        L"Vybranou klávesovou zkratku se nepodařilo zaregistrovat, protože ji už používá jiná aplikace.\nZkuste prosím jinou kombinaci (např. Ctrl + Alt + N nebo Ctrl + Shift + F9)."
    },
    // 2: German
    {
        L"de", L"Deutsch",
        L"peekTrigger", L"peekTrigger – Einstellungen",
        L"Vorschau", L"Einstellungen",
        L"Sichtbar", L"Ausgeblendet",
        L"peekTrigger bereit",
        L"Läuft im Infobereich. Drücke %ls zum Umschalten oder Rechtsklick für Einstellungen.",
        L"Tastenkürzel %ls wird bereits verwendet. Wähle in den Einstellungen ein anderes.",
        L"Vorschau anzeigen (%ls)", L"Vorschau ausblenden (%ls)",
        L"Quellmonitor", L"Vorschaugröße", L"%d px Breite",
        L"Klick-Durchlass", L"Immer im Vordergrund", L"Position zurücksetzen (unten rechts)",
        L"Einstellungen...", L"Beenden",
        L"Monitor %d – %d×%d (primär)",
        L"Monitor %d – %d×%d (sekundär, %ls)",
        L"Monitor %d – %d×%d (sekundär)",
        L"links", L"rechts", L"oben", L"unten",
        L"Quellmonitor:", L"Aktual.",
        L"Vorschau anzeigen auf:", L"Primärer Monitor", L"Monitor unter Cursor", L"Bestimmter: ",
        L"Tastenkürzel:", L"Standard",
        L"Neues Kürzel drücken...", L"Strg, Alt, Shift oder Win hinzufügen!", L"Nicht gesetzt",
        L"Vorschaubreite:", L"Deckkraft:", L"Randabstand (px):", L"FPS-Limit:",
        L"Sprache:",
        L"Immer im Vordergrund (über anderen Fenstern)",
        L"Klick-Durchlass (Klicks gehen durch das Fenster hindurch)",
        L"Mauszeiger in der Vorschau anzeigen",
        L"Vorschau von Aufnahme ausschließen (keine Spiegelschleife)",
        L"Automatisch mit Windows starten",
        L"Inaktiv (0 % CPU/GPU)", L"DXGI GPU (aktiv)", L"GDI-Fallback (aktiv)",
        L"Aufnahmefehler", L"Verbinde...",
        L"Vorschau: %ls  •  Kürzel: %ls (aktiv)",
        L"Vorschau: %ls  •  WARNUNG: Kürzel %ls ist bereits belegt!",
        L"Vorschau zeigen", L"Vorschau ausblenden", L"Speichern", L"Schließen",
        L"Das gewählte Tastenkürzel konnte nicht registriert werden, da es bereits von einer anderen App verwendet wird.\nBitte wähle eine andere Kombination (z. B. Ctrl + Alt + N oder Ctrl + Shift + F9)."
    },
    // 3: Spanish
    {
        L"es", L"Español",
        L"peekTrigger", L"peekTrigger – Configuración",
        L"Vista previa", L"Configuración",
        L"Visible", L"Oculto",
        L"peekTrigger listo",
        L"Ejecutándose en la bandeja. Pulsa %ls para mostrar u ocultar, o clic derecho para Configuración.",
        L"El atajo %ls está en uso. Abre Configuración para elegir otro.",
        L"Mostrar vista (%ls)", L"Ocultar vista (%ls)",
        L"Monitor origen", L"Tamaño", L"%d px ancho",
        L"Clic a través", L"Siempre encima", L"Restablecer posición (abajo derecha)",
        L"Configuración...", L"Salir",
        L"Monitor %d – %d×%d (principal)",
        L"Monitor %d – %d×%d (secundario, %ls)",
        L"Monitor %d – %d×%d (secundario)",
        L"izquierda", L"derecha", L"arriba", L"abajo",
        L"Monitor origen:", L"Actualizar",
        L"Mostrar vista en:", L"Monitor principal", L"Monitor bajo el cursor", L"Específico: ",
        L"Atajo global:", L"Predet.",
        L"Pulsa nuevo atajo...", L"¡Añade Ctrl, Alt, Shift o Win!", L"Sin asignar",
        L"Ancho:", L"Opacidad:", L"Margen (px):", L"Límite FPS:",
        L"Idioma:",
        L"Siempre encima (sobre otras ventanas)",
        L"Clic a través (los clics pasan a la ventana o juego debajo)",
        L"Mostrar cursor del ratón en la vista previa",
        L"Excluir vista previa de la captura (sin bucle)",
        L"Iniciar automáticamente con Windows",
        L"Inactivo (0% CPU/GPU)", L"DXGI GPU (activo)", L"Respaldo GDI (activo)",
        L"Error de captura", L"Conectando...",
        L"Vista: %ls  •  Atajo: %ls (activo)",
        L"Vista: %ls  •  AVISO: ¡El atajo %ls está en uso!",
        L"Mostrar vista", L"Ocultar vista", L"Guardar", L"Cerrar",
        L"No se pudo registrar el atajo porque otra aplicación ya lo está usando.\nPrueba con otra combinación (p. ej. Ctrl + Alt + N o Ctrl + Shift + F9)."
    },
    // 4: French
    {
        L"fr", L"Français",
        L"peekTrigger", L"peekTrigger – Paramètres",
        L"Aperçu", L"Paramètres",
        L"Affiché", L"Masqué",
        L"peekTrigger prêt",
        L"Actif dans la barre système. Appuyez sur %ls pour basculer ou clic droit pour les Paramètres.",
        L"Le raccourci %ls est déjà utilisé. Ouvrez les Paramètres pour en choisir un autre.",
        L"Afficher l'aperçu (%ls)", L"Masquer l'aperçu (%ls)",
        L"Écran source", L"Taille de l'aperçu", L"%d px largeur",
        L"Clic traversant", L"Toujours au premier plan", L"Réinitialiser position (bas droite)",
        L"Paramètres...", L"Quitter",
        L"Écran %d – %d×%d (principal)",
        L"Écran %d – %d×%d (secondaire, %ls)",
        L"Écran %d – %d×%d (secondaire)",
        L"gauche", L"droite", L"haut", L"bas",
        L"Écran source :", L"Actualiser",
        L"Afficher l'aperçu sur :", L"Écran principal", L"Écran sous le curseur", L"Spécifique : ",
        L"Raccourci global :", L"Défaut",
        L"Nouveau raccourci...", L"Ajoutez Ctrl, Alt, Shift ou Win !", L"Non défini",
        L"Largeur :", L"Opacité :", L"Marge (px) :", L"Limite FPS :",
        L"Langue :",
        L"Toujours au premier plan (au-dessus des autres fenêtres)",
        L"Clic traversant (les clics passent vers la fenêtre/le jeu dessous)",
        L"Afficher le curseur de la souris dans l'aperçu",
        L"Exclure l'aperçu de la capture (sans boucle miroir)",
        L"Démarrer automatiquement avec Windows",
        L"Inactif (0 % CPU/GPU)", L"DXGI GPU (actif)", L"Secours GDI (actif)",
        L"Erreur de capture", L"Connexion...",
        L"Aperçu : %ls  •  Raccourci : %ls (actif)",
        L"Aperçu : %ls  •  ATTENTION : %ls déjà utilisé !",
        L"Afficher l'aperçu", L"Masquer l'aperçu", L"Enregistrer", L"Fermer",
        L"Impossible d'enregistrer le raccourci car une autre application l'utilise déjà.\nEssayez une autre combinaison (ex. Ctrl + Alt + N ou Ctrl + Shift + F9)."
    },
    // 5: Italian
    {
        L"it", L"Italiano",
        L"peekTrigger", L"peekTrigger – Impostazioni",
        L"Anteprima", L"Impostazioni",
        L"Visibile", L"Nascosta",
        L"peekTrigger pronto",
        L"In esecuzione nell'area di notifica. Premi %ls o clic destro per Impostazioni.",
        L"La scorciatoia %ls è già in uso. Apri Impostazioni per sceglierne un'altra.",
        L"Mostra anteprima (%ls)", L"Nascondi anteprima (%ls)",
        L"Monitor sorgente", L"Dimensione", L"%d px larghezza",
        L"Click-through", L"Sempre in primo piano", L"Ripristina posizione (in basso a destra)",
        L"Impostazioni...", L"Esci",
        L"Monitor %d – %d×%d (principale)",
        L"Monitor %d – %d×%d (secondario, %ls)",
        L"Monitor %d – %d×%d (secondario)",
        L"sinistra", L"destra", L"alto", L"basso",
        L"Monitor sorgente:", L"Aggiorna",
        L"Mostra anteprima su:", L"Monitor principale", L"Monitor sotto il cursore", L"Specifico: ",
        L"Scorciatoia globale:", L"Predef.",
        L"Premi nuova scorciatoia...", L"Aggiungi Ctrl, Alt, Shift o Win!", L"Non impostata",
        L"Larghezza:", L"Opacità:", L"Margine (px):", L"Limite FPS:",
        L"Lingua:",
        L"Sempre in primo piano (sopra le altre finestre)",
        L"Click-through (i clic passano alle finestre/giochi sotto)",
        L"Mostra il cursore del mouse nell'anteprima",
        L"Escludi anteprima dalla cattura (evita loop)",
        L"Avvia automaticamente con Windows",
        L"Inattivo (0% CPU/GPU)", L"DXGI GPU (attivo)", L"Fallback GDI (attivo)",
        L"Errore cattura", L"Connessione...",
        L"Anteprima: %ls  •  Scorciatoia: %ls (attiva)",
        L"Anteprima: %ls  •  AVVISO: %ls è occupata!",
        L"Mostra anteprima", L"Nascondi anteprima", L"Salva", L"Chiudi",
        L"Impossibile registrare la scorciatoia perché un'altra app la sta già usando.\nProva un'altra combinazione (es. Ctrl + Alt + N o Ctrl + Shift + F9)."
    },
    // 6: Polish
    {
        L"pl", L"Polski",
        L"peekTrigger", L"peekTrigger – Ustawienia",
        L"Podgląd", L"Ustawienia",
        L"Widoczny", L"Ukryty",
        L"peekTrigger gotowy",
        L"Działa w zasobniku. Naciśnij %ls lub kliknij PPM, aby otworzyć Ustawienia.",
        L"Skrót %ls jest już zajęty. Otwórz Ustawienia, aby wybrać inny.",
        L"Pokaż podgląd (%ls)", L"Ukryj podgląd (%ls)",
        L"Monitor źródłowy", L"Rozmiar podglądu", L"%d px szer.",
        L"Klikanie przez okno", L"Zawsze na wierzchu", L"Przywróć pozycję (prawy dolny róg)",
        L"Ustawienia...", L"Zakończ",
        L"Monitor %d – %d×%d (główny)",
        L"Monitor %d – %d×%d (dodatkowy, %ls)",
        L"Monitor %d – %d×%d (dodatkowy)",
        L"po lewej", L"po prawej", L"na górze", L"na dole",
        L"Monitor źródłowy:", L"Odśwież",
        L"Wyświetl podgląd na:", L"Monitor główny", L"Monitor pod kursorem", L"Konkretny: ",
        L"Skrót globalny:", L"Domyślny",
        L"Naciśnij nowy skrót...", L"Dodaj Ctrl, Alt, Shift lub Win!", L"Nie ustawiono",
        L"Szerokość:", L"Przezroczystość:", L"Margines (px):", L"Limit FPS:",
        L"Język:",
        L"Zawsze na wierzchu (nad innymi oknami)",
        L"Klikanie przez podgląd (kliknięcia trafiają pod okno, np. do gry)",
        L"Pokaż kursor myszy w podglądzie",
        L"Ukryj podgląd przed przechwytywaniem (bez pętli)",
        L"Uruchamiaj automatycznie z systemem Windows",
        L"Bezczynny (0% CPU/GPU)", L"DXGI GPU (działa)", L"Zapas GDI (działa)",
        L"Błąd przechwytywania", L"Łączenie...",
        L"Podgląd: %ls  •  Skrót: %ls (aktywny)",
        L"Podgląd: %ls  •  UWAGA: Skrót %ls jest zajęty!",
        L"Pokaż podgląd", L"Ukryj podgląd", L"Zapisz", L"Zamknij",
        L"Nie udało się zarejestrować skrótu, ponieważ używa go już inna aplikacja.\nSpróbuj innej kombinacji (np. Ctrl + Alt + N lub Ctrl + Shift + F9)."
    },
    // 7: Portuguese
    {
        L"pt", L"Português",
        L"peekTrigger", L"peekTrigger – Configurações",
        L"Prévia", L"Configurações",
        L"Visível", L"Oculto",
        L"peekTrigger pronto",
        L"Em execução na bandeja. Pressione %ls para alternar ou clique com o botão direito para Configurações.",
        L"O atalho %ls já está em uso. Abra Configurações para escolher outro.",
        L"Mostrar prévia (%ls)", L"Ocultar prévia (%ls)",
        L"Monitor de origem", L"Tamanho", L"%d px largura",
        L"Clique através", L"Sempre no topo", L"Redefinir posição (inferior direito)",
        L"Configurações...", L"Sair",
        L"Monitor %d – %d×%d (principal)",
        L"Monitor %d – %d×%d (secundário, %ls)",
        L"Monitor %d – %d×%d (secundário)",
        L"esquerda", L"direita", L"acima", L"abaixo",
        L"Monitor de origem:", L"Atualizar",
        L"Exibir prévia em:", L"Monitor principal", L"Monitor sob o cursor", L"Específico: ",
        L"Atalho global:", L"Padrão",
        L"Pressione novo atalho...", L"Adicione Ctrl, Alt, Shift ou Win!", L"Não definido",
        L"Largura:", L"Opacidade:", L"Margem (px):", L"Limite de FPS:",
        L"Idioma:",
        L"Sempre no topo (acima de outras janelas)",
        L"Clique através (os cliques passam para janelas/jogos abaixo)",
        L"Mostrar cursor do mouse na prévia",
        L"Excluir prévia da captura (evitar loop)",
        L"Iniciar automaticamente com o Windows",
        L"Inativo (0% CPU/GPU)", L"DXGI GPU (ativo)", L"Fallback GDI (ativo)",
        L"Erro de captura", L"Conectando...",
        L"Prévia: %ls  •  Atalho: %ls (ativo)",
        L"Prévia: %ls  •  AVISO: %ls está em uso por outro app!",
        L"Mostrar prévia", L"Ocultar prévia", L"Salvar", L"Fechar",
        L"Não foi possível registrar o atalho porque outro aplicativo já o está usando.\nTente outra combinação (ex.: Ctrl + Alt + N ou Ctrl + Shift + F9)."
    },
    // 8: Russian
    {
        L"ru", L"Русский",
        L"peekTrigger", L"peekTrigger – Настройки",
        L"Предпросмотр", L"Настройки",
        L"Показан", L"Скрыт",
        L"peekTrigger готов",
        L"Работает в трее. Нажмите %ls для показа/скрытия или ПКМ для Настроек.",
        L"Сочетание %ls уже занято. Откройте Настройки, чтобы выбрать другое.",
        L"Показать (%ls)", L"Скрыть (%ls)",
        L"Исходный монитор", L"Размер", L"%d px ширина",
        L"Клик сквозь окно", L"Поверх всех окон", L"Сбросить позицию (справа внизу)",
        L"Настройки...", L"Выход",
        L"Монитор %d – %d×%d (основной)",
        L"Монитор %d – %d×%d (доп., %ls)",
        L"Монитор %d – %d×%d (доп.)",
        L"слева", L"справа", L"сверху", L"снизу",
        L"Исходный монитор:", L"Обновить",
        L"Показывать на:", L"Основной монитор", L"Монитор под курсором", L"Конкретный: ",
        L"Горячая клавиша:", L"Сброс",
        L"Нажмите сочетание...", L"Добавьте Ctrl, Alt, Shift или Win!", L"Не задана",
        L"Ширина:", L"Прозрачность:", L"Отступ (px):", L"Лимит FPS:",
        L"Язык:",
        L"Поверх всех окон",
        L"Клик сквозь окно (клики проходят в окна/игры под ним)",
        L"Показывать курсор мыши внутри окна",
        L"Исключить окно из захвата (без зеркала)",
        L"Запускать автоматически с Windows",
        L"Простой (0% CPU/GPU)", L"DXGI GPU (работает)", L"GDI резерв (работает)",
        L"Ошибка захвата", L"Подключение...",
        L"Окно: %ls  •  Клавиша: %ls (активна)",
        L"Окно: %ls  •  ВНИМАНИЕ: %ls уже занята!",
        L"Показать окно", L"Скрыть окно", L"Сохранить", L"Закрыть",
        L"Не удалось зарегистрировать горячую клавишу, так как она уже занята другим приложением.\nПопробуйте другое сочетание (например, Ctrl + Alt + N или Ctrl + Shift + F9)."
    },
    // 9: Ukrainian
    {
        L"uk", L"Українська",
        L"peekTrigger", L"peekTrigger – Налаштування",
        L"Попередній перегляд", L"Налаштування",
        L"Показано", L"Приховано",
        L"peekTrigger готовий",
        L"Працює в треї. Натисніть %ls для показу/приховування або ПКМ для Налаштувань.",
        L"Комбінація %ls вже зайнята. Відкрийте Налаштування, щоб вибрати іншу.",
        L"Показати (%ls)", L"Приховати (%ls)",
        L"Вихідний монітор", L"Розмір", L"%d px ширина",
        L"Клік крізь вікно", L"Поверх усіх вікон", L"Скинути позицію (праворуч унизу)",
        L"Налаштування...", L"Вихід",
        L"Монітор %d – %d×%d (основний)",
        L"Монітор %d – %d×%d (додатк., %ls)",
        L"Монітор %d – %d×%d (додатк.)",
        L"ліворуч", L"праворуч", L"зверху", L"знизу",
        L"Вихідний монітор:", L"Оновити",
        L"Показувати на:", L"Основний монітор", L"Монітор під курсором", L"Конкретний: ",
        L"Гаряча клавіша:", L"Скинути",
        L"Натисніть комбінацію...", L"Додайте Ctrl, Alt, Shift або Win!", L"Не задано",
        L"Ширина:", L"Непрозорість:", L"Відступ (px):", L"Ліміт FPS:",
        L"Мова:",
        L"Поверх усіх вікон",
        L"Клік крізь вікно (кліки проходять у вікна/ігри під ним)",
        L"Показувати курсор миші всередині вікна",
        L"Виключити вікно із захоплення (без дзеркала)",
        L"Запускати автоматично з Windows",
        L"Простій (0% CPU/GPU)", L"DXGI GPU (працює)", L"GDI резерв (працює)",
        L"Помилка захоплення", L"Підключення...",
        L"Вікно: %ls  •  Клавіша: %ls (активна)",
        L"Вікно: %ls  •  УВАГА: %ls вже зайнята!",
        L"Показати вікно", L"Приховати вікно", L"Зберегти", L"Закрити",
        L"Не вдалося зареєструвати гарячу клавішу, оскільки її вже використовує інша програма.\nСпробуйте іншу комбінацію (наприклад, Ctrl + Alt + N або Ctrl + Shift + F9)."
    },
    // 10: Japanese
    {
        L"ja", L"日本語",
        L"peekTrigger", L"peekTrigger – 設定",
        L"プレビュー", L"設定",
        L"表示中", L"非表示",
        L"peekTrigger 準備完了",
        L"システムトレイで待機中です。%ls で切替、右クリックで設定を開きます。",
        L"ホットキー %ls は既に使用されています。設定から変更してください。",
        L"プレビューを表示 (%ls)", L"プレビューを非表示 (%ls)",
        L"キャプチャ元", L"サイズ", L"幅 %d px",
        L"クリック透過", L"常に最前面", L"位置をリセット (右下)",
        L"設定...", L"終了",
        L"モニター %d – %d×%d (メイン)",
        L"モニター %d – %d×%d (サブ, %ls)",
        L"モニター %d – %d×%d (サブ)",
        L"左", L"右", L"上", L"下",
        L"キャプチャ元:", L"更新",
        L"表示先モニター:", L"メインモニター", L"カーソル下のモニター", L"指定: ",
        L"ホットキー:", L"既定",
        L"キーを押してください...", L"Ctrl/Alt/Shift/Winを含めてください", L"未設定",
        L"幅:", L"不透明度:", L"余白 (px):", L"FPS 上限:",
        L"言語:",
        L"常に最前面に表示",
        L"クリック透過 (下のウィンドウやゲームへ操作を通す)",
        L"プレビュー内にマウスカーソルを表示",
        L"キャプチャから除外 (無限ミラー防止)",
        L"Windows 起動時に自動実行",
        L"待機中 (0% CPU/GPU)", L"DXGI GPU (動作中)", L"GDI 代替 (動作中)",
        L"キャプチャエラー", L"接続中...",
        L"状態: %ls  •  ホットキー: %ls (有効)",
        L"状態: %ls  •  警告: %ls は使用中です!",
        L"表示する", L"非表示にする", L"保存", L"閉じる",
        L"選択したホットキーは他のアプリで使用中のため登録できませんでした。\n別の組み合わせをお試しください (例: Ctrl + Alt + N や Ctrl + Shift + F9)。"
    },
    // 11: Chinese (Simplified)
    {
        L"zh", L"中文 (简体)",
        L"peekTrigger", L"peekTrigger – 设置",
        L"预览", L"设置",
        L"已显示", L"已隐藏",
        L"peekTrigger 已就绪",
        L"正在系统托盘运行。按 %ls 切换预览，或右键打开设置。",
        L"快捷键 %ls 已被占用，请在设置中更换其他快捷键。",
        L"显示预览 (%ls)", L"隐藏预览 (%ls)",
        L"源显示器", L"预览大小", L"宽度 %d px",
        L"鼠标穿透", L"始终置顶", L"重置位置 (右下角)",
        L"设置...", L"退出",
        L"显示器 %d – %d×%d (主屏)",
        L"显示器 %d – %d×%d (副屏, %ls)",
        L"显示器 %d – %d×%d (副屏)",
        L"左侧", L"右侧", L"上方", L"下方",
        L"源显示器:", L"刷新",
        L"显示预览于:", L"主显示器", L"鼠标所在显示器", L"指定: ",
        L"全局快捷键:", L"默认",
        L"请按下新快捷键...", L"请配合 Ctrl、Alt、Shift 或 Win!", L"未设置",
        L"预览宽度:", L"不透明度:", L"边距 (px):", L"FPS 上限:",
        L"语言:",
        L"始终置顶 (在其他窗口上方)",
        L"鼠标穿透 (点击可穿透至下方窗口或游戏)",
        L"在预览中显示鼠标指针",
        L"从捕获中排除预览窗口 (防止套娃)",
        L"随 Windows 自动启动",
        L"空闲 (0% CPU/GPU)", L"DXGI GPU (运行中)", L"GDI 后备 (运行中)",
        L"捕获错误", L"正在连接...",
        L"状态: %ls  •  快捷键: %ls (已启用)",
        L"状态: %ls  •  警告: %ls 已被其他应用占用!",
        L"显示预览", L"隐藏预览", L"保存", L"关闭",
        L"无法注册所选快捷键，因为其他应用正在使用该组合。\n请尝试其他快捷键 (例如 Ctrl + Alt + N 或 Ctrl + Shift + F9)。"
    }
};

inline int GetLanguageCount() {
    return (int)(sizeof(kLanguages) / sizeof(kLanguages[0]));
}

inline int FindLanguageIndex(const std::wstring& code) {
    if (code.empty()) return 0;
    for (int i = 0; i < GetLanguageCount(); ++i) {
        if (_wcsicmp(kLanguages[i].code, code.c_str()) == 0) {
            return i;
        }
    }
    return 0;
}

inline const LangPack& GetLanguageByIndex(int idx) {
    int count = GetLanguageCount();
    if (idx < 0 || idx >= count) return kLanguages[0];
    return kLanguages[idx];
}

inline const LangPack& GetLanguage(const std::wstring& code) {
    return kLanguages[FindLanguageIndex(code)];
}
