//****************************************************************************************
//
// CvEmu2 versione 0.3.0-beta
//
// Ideato progettato e relizzato da Giovanni Ortu
//
// Il programma utilizza le seguenti librerie e porzioni di codice:
//
// Cpu 6502    : Basato sul codice scritto da Neil Bradley.
// Vdp 9929    : EMULib Emulation Library, Copyright (C) Marat Fayzullin 1996-2002
// Pia 6821    : Emulatore ricavato dal MAME
// Audio 76489 : EMULib Emulation Library, Copyright (C) Marat Fayzullin 1996-2002
//
//
//
// Librerie    : SDL
// Compilatore : DEV-C++ 4.9.7.9 gcc
//
//****************************************************************************************

//******************************************************
//
// Funzioni per la gestione del menu interno
//
//******************************************************

#include <time.h>
#include <stdbool.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <algorithm>
#include <string>
#include <vector>
#ifdef WINDOWS
#include <windows.h>
#include <direct.h>
#include <io.h>
#define MKDIR(path) _mkdir(path)
#else
#include <libgen.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR(path) mkdir(path, 0755)
#endif
#include "menu.h"
#include "../savestate/savestate.h"
#include "../mem/cvmemory.h"
#include "../cpu/cpu6502.h"

extern char RomName[255];
extern char BiosName[255];
extern BYTE *cvMemory;

//******************************************************
// Struttura contenente il Menu
//
// String : Stringa descrittiva dell'operazione
// func   : Funzione da richiamare
//******************************************************

#define MENU_ITEMS 6

struct
{

  char String[20];
  void (*func)();

} MenuItems[MENU_ITEMS] =
    {
        {"LOAD ROM", LoadRom},
        {"-----------", NULL},
        {"SAVE STATE", SaveState},
        {"LOAD STATE", LoadState},
        {"-----------", NULL},
        {"SNAPSHOT", Snapshot}};

//******************************************************
// Inizializzazione del Menu
//******************************************************

void InitMenu(void)
{

  MenuRect.w = MENU_WIDTH;
  MenuRect.h = MENU_HEIGHT;
  MenuRect.x = (VIDEO_WIDTH - MENU_WIDTH) / 2;
  MenuRect.y = (VIDEO_HEIGHT - MENU_HEIGHT) / 2;

  Menu = SDL_CreateRGBSurface(0, MENU_WIDTH, MENU_HEIGHT, 8, 0, 0, 0, 0);
  SDL_SetPaletteColors(Menu->format->palette, SDL_CvPal, 0, 16);
  SDL_SetSurfaceBlendMode(Menu, SDL_BLENDMODE_BLEND);
  font = initFont(1, 1, 1, 20);
  fontDark = initFont(0, 0, 0, 20);

}

//******************************************************
// Ritraccia del Menu
//******************************************************

void DrawMenu(int Selected)
{

  // Cancella lo schermo ricopiando l'ultima immagine dell'emulatore

  SDL_UpperBlit(CvScreen, NULL, WindowSurface, &CvRect);

  // Disegna sul menu un rettangolo
  color = SDL_MapRGB(Menu->format, 0x00, 0x3f, 0x7f);
  SDL_FillRect(Menu, NULL, color);

  // Scrive l'intestazione
  drawString(Menu, font, (int)(0.5 * (MENU_WIDTH - 8 * 10)), 10, "CREATIVEMU");

  // Coordinate e dimensione del rettangolo che seleziona la scelta
  rect2.w = MENU_WIDTH - 10;
  rect2.h = 10;
  rect2.x = 5;
  rect2.y = 34 + Selected * 10;
  color = SDL_MapRGB(Menu->format, 0x7f, 0x7f, 0x3f);
  SDL_FillRect(Menu, &rect2, color);

  // Scrivo gli elementi del menu
  for (int i = 0; i < MENU_ITEMS; i++)
    drawString(Menu, i==Selected ? fontDark : font, (int)(0.5 * (MENU_WIDTH - 8 * strlen(MenuItems[i].String))), 30 + i * 10, MenuItems[i].String);

  // Setto la trasparenza del menu...
  SDL_SetSurfaceAlphaMod(Menu, 220);
  // ...lo copio sullo schermo...
  SDL_UpperBlit(Menu, NULL, WindowSurface, &MenuRect);

  // ... e ripristino la trasparenza...
  SDL_SetSurfaceAlphaMod(Menu, 255);

  // ... e lo visualizzo.
  PresentScreen();
}

//******************************************************
// Mostra il menu e gestisce i tasti
//******************************************************

void ShowMenu(void)
{

  int KeySymbol, Selected = 0, OldSel;

  if (sMenu)
  {

    // Metto in pausa l'emulazione
    Paused = true;
    SDL_PauseAudio(1);

    // Inizializzo il menu
    InitMenu();

    // Setto i colori dell'ultima immagine dell'emulazione in scala di grigi
    GrayVideo();

    // Disegno il menu.
    DrawMenu(Selected);

    // Verifica dei tasti...
    while (sMenu)
    {

      // Ritraccio il menu solo se la selezione cambia
      OldSel = Selected;

      // Pool degli eventi SDL
      if (SDL_PollEvent(&event))
      {
        KeySymbol = event.key.keysym.sym;

        switch (event.type)
        {
        case SDL_QUIT:
          done = true;
          sMenu = false;
          break;

        case SDL_KEYDOWN:
          switch (KeySymbol)
          {
          // Uscita dal menu
          case SDLK_TAB:
          case SDLK_ESCAPE:
            sMenu = false;
            break;

          // Scelta dell'elemento del menu
          case SDLK_DOWN:
            Selected++;
            if (Selected >= MENU_ITEMS)
              Selected = 0;
            break;
          case SDLK_UP:
            Selected--;
            if (Selected < 0)
              Selected = MENU_ITEMS - 1;
            break;

          // Selezione
          case SDLK_RETURN:
            if (MenuItems[Selected].func != NULL)
              MenuItems[Selected].func();
            sMenu = false;
            break;

          default:
            break;
          }
        }
      }

      // Ritraccio il menu solo se la selezione cambia
      if (OldSel != Selected)
        DrawMenu(Selected);
    }
  }

  // Se devo invece disattivare il menu...
  if (!sMenu)
  {
    // Disattivo la pausa...
    Paused = false;
    SDL_PauseAudio(0);
  }
}

//******************************************************
// Cambia la palette dello schermo in toni di grigio
//******************************************************

void GrayVideo(void)
{
  SDL_SetPaletteColors(CvScreen->format->palette, SDL_CvPalBw, 0, 16);
  SDL_UpperBlit(CvScreen, NULL, WindowSurface, &CvRect);
  PresentScreen();
}

//******************************************************
// Mette in pausa l'emulazione
//******************************************************

void PauseCv(void)
{
  // Se sono in pausa...
  if (Paused)
  {
    // Disativa il timer video
    if (sMenu)
    {
      sMenu = false;
      ShowMenu();
    }
    GrayVideo();
    font = initFont(0, 0, 1, 20);
    rect2.w = 50;
    rect2.h = 16;
    rect2.x = VIDEO_WIDTH / 2 - 25;
    rect2.y = VIDEO_HEIGHT / 2;
    color = SDL_MapRGB(WindowSurface->format, 0x90, 0x9f, 0xdf);
    SDL_FillRect(WindowSurface, &rect2, color);
    drawString(WindowSurface, font, VIDEO_WIDTH / 2 - 20, VIDEO_HEIGHT / 2, "PAUSE");
    PresentScreen();
  }
}

//******************************************************
// Salva una foto dell'emulatore
//******************************************************

void Snapshot(void)
{
  char name[255];

  if (MKDIR("snapshots") != 0 && errno != EEXIST)
  {
    printf("Impossibile creare la cartella snapshots\n");
    return;
  }

  snprintf(name, sizeof(name), "snapshots/shot_%lld.bmp", static_cast<long long>(time(NULL)));

  SDL_SetPaletteColors(CvScreen->format->palette, SDL_CvPal, 0, 16);

  SDL_SaveBMP(CvScreen, name);
  SDL_SetPaletteColors(CvScreen->format->palette, SDL_CvPalBw, 0, 16);
}

namespace
{

struct RomBrowserEntry
{
  std::string name;
  bool isDir;
  bool isParent;
};

bool hasRomExtension(const std::string &name)
{
  if (name.size() < 4)
    return false;
  std::string ext = name.substr(name.size() - 4);
  for (char &c : ext)
    c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  return (ext == ".rom" || ext == ".bin");
}

std::string toUpperString(const std::string &s)
{
  std::string out = s;
  for (char &c : out)
    c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  return out;
}

bool caseInsensitiveLess(const std::string &a, const std::string &b)
{
  size_t len = (a.size() < b.size()) ? a.size() : b.size();
  for (size_t i = 0; i < len; ++i)
  {
    int ca = tolower(static_cast<unsigned char>(a[i]));
    int cb = tolower(static_cast<unsigned char>(b[i]));
    if (ca != cb)
      return ca < cb;
  }
  return a.size() < b.size();
}

std::string fitTextToWidth(SDLFont *f, const std::string &text, int maxPx, bool trimLeft = false)
{
  if (!f || stringWidth(f, "%s", text.c_str()) <= maxPx)
    return text;

  const std::string ellipsis = "..";
  if (trimLeft)
  {
    for (size_t start = 1; start < text.size(); ++start)
    {
      std::string candidate = ellipsis + text.substr(start);
      if (stringWidth(f, "%s", candidate.c_str()) <= maxPx)
        return candidate;
    }
  }
  else
  {
    for (size_t len = text.size(); len > 0; --len)
    {
      std::string candidate = text.substr(0, len - 1) + ellipsis;
      if (stringWidth(f, "%s", candidate.c_str()) <= maxPx)
        return candidate;
    }
  }
  return ellipsis;
}

std::string buildDirPath(const std::string &romsRoot, const std::string &subDir)
{
  if (subDir.empty())
    return romsRoot;
  return romsRoot + "/" + subDir;
}

std::string parentSubDir(const std::string &subDir, std::string &exitedFolder)
{
  size_t slash = subDir.rfind('/');
  if (slash == std::string::npos)
  {
    exitedFolder = subDir;
    return "";
  }
  exitedFolder = subDir.substr(slash + 1);
  return subDir.substr(0, slash);
}

bool scanRomDirectory(const std::string &romsRoot, const std::string &subDir, std::vector<RomBrowserEntry> &entries)
{
  entries.clear();
  std::string currentPath = buildDirPath(romsRoot, subDir);

  if (!subDir.empty())
    entries.push_back({"..", true, true});

  std::vector<RomBrowserEntry> found;

#ifdef WINDOWS
  struct _finddata_t c_file;
  std::string searchPath = currentPath + "/*";
  intptr_t hFile = _findfirst(searchPath.c_str(), &c_file);
  if (hFile == -1)
  {
    if (errno != ENOENT)
      return false;
    return true;
  }
  do
  {
    std::string name(c_file.name);
    if (name.empty() || name[0] == '.')
      continue;
    bool isDir = (c_file.attrib & _A_SUBDIR) != 0;
    if (isDir || hasRomExtension(name))
      found.push_back({name, isDir, false});
  } while (_findnext(hFile, &c_file) == 0);
  _findclose(hFile);
#else
  DIR *dir = opendir(currentPath.c_str());
  if (dir == NULL)
  {
    printf("Error: Could not open directory %s: %s\n", currentPath.c_str(), strerror(errno));
    return false;
  }
  struct dirent *ent;
  while ((ent = readdir(dir)) != NULL)
  {
    std::string name(ent->d_name);
    if (name.empty() || name[0] == '.')
      continue;

    std::string fullItemPath = currentPath + "/" + name;
    struct stat st;
    bool isDir = false;
    if (stat(fullItemPath.c_str(), &st) == 0)
      isDir = S_ISDIR(st.st_mode);

    if (isDir || hasRomExtension(name))
      found.push_back({name, isDir, false});
  }
  closedir(dir);
#endif

  std::sort(found.begin(), found.end(), [](const RomBrowserEntry &a, const RomBrowserEntry &b) {
    if (a.isDir != b.isDir)
      return a.isDir > b.isDir; // Directories first
    return caseInsensitiveLess(a.name, b.name);
  });

  entries.insert(entries.end(), found.begin(), found.end());
  return true;
}

} // namespace

void LoadRom(void)
{
  static std::string lastSubDir;

  // Get executable path to resolve root directory
  char exePath[1024] = {0};
  char rootDir[1024] = ".";
  #ifdef WINDOWS
    GetModuleFileName(NULL, exePath, sizeof(exePath));
  #else
    ssize_t len = readlink("/proc/self/exe", exePath, sizeof(exePath) - 1);
    if (len != -1) exePath[len] = '\0';
  #endif

  if (strlen(exePath) > 0) {
    char *lastSlash = strrchr(exePath, '/');
    #ifdef WINDOWS
      if (!lastSlash) lastSlash = strrchr(exePath, '\\');
    #endif

    if (lastSlash) {
      size_t dirLen = static_cast<size_t>(lastSlash - exePath);
      if (dirLen >= sizeof(rootDir)) dirLen = sizeof(rootDir) - 1;
      strncpy(rootDir, exePath, dirLen);
      rootDir[dirLen] = '\0';
    }
  }

  std::string romsRoot = std::string(rootDir) + "/roms";
  std::string currentSubDir = lastSubDir;
  std::vector<RomBrowserEntry> entries;

  if (!scanRomDirectory(romsRoot, currentSubDir, entries))
  {
    currentSubDir.clear();
    scanRomDirectory(romsRoot, currentSubDir, entries);
  }

  printf("Searching for ROMs in: %s\n", buildDirPath(romsRoot, currentSubDir).c_str());

  if (entries.empty()) {
    SDL_UpperBlit(CvScreen, NULL, WindowSurface, &CvRect);
    SDL_Rect outerRect = { 10, 90, 300, 70 };
    SDL_Rect innerRect = { 12, 92, 296, 66 };
    SDL_FillRect(WindowSurface, &outerRect, SDL_MapRGB(WindowSurface->format, 255, 0, 0));
    SDL_FillRect(WindowSurface, &innerRect, SDL_MapRGB(WindowSurface->format, 63, 0, 0));

    char errorMsg[1080];
    snprintf(errorMsg, sizeof(errorMsg), "NO ROMS FOUND in %s", romsRoot.c_str());
    drawString(WindowSurface, font, 20, 98, "%s", fitTextToWidth(font, errorMsg, 276).c_str());
    drawString(WindowSurface, font, 20, 118, "Check folder...");
    PresentScreen();
    bool keyPressed = false;
    while (!keyPressed && !done) {
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) done = true;
        else if (ev.type == SDL_KEYDOWN) keyPressed = true;
      }
      SDL_Delay(16);
    }
    return;
  }

  int selected = 0;
  int scrollOffset = 0;
  bool inputDone = false;
  bool inputCancel = false;
  std::string selectedRomPath;
  const int maxVisible = 10;

  auto navigateUp = [&]() {
    if (currentSubDir.empty())
      return;
    std::string exitedFolder;
    std::string nextSubDir = parentSubDir(currentSubDir, exitedFolder);
    std::vector<RomBrowserEntry> nextEntries;
    if (scanRomDirectory(romsRoot, nextSubDir, nextEntries))
    {
      currentSubDir = nextSubDir;
      entries.swap(nextEntries);
      selected = 0;
      scrollOffset = 0;
      for (int idx = 0; idx < static_cast<int>(entries.size()); ++idx)
      {
        if (entries[idx].isDir && !entries[idx].isParent && entries[idx].name == exitedFolder)
        {
          selected = idx;
          if (selected >= maxVisible)
            scrollOffset = selected - maxVisible + 1;
          break;
        }
      }
    }
  };

  auto enterDirectory = [&](const std::string &dirName) {
    std::string nextSubDir = currentSubDir.empty() ? dirName : (currentSubDir + "/" + dirName);
    std::vector<RomBrowserEntry> nextEntries;
    if (scanRomDirectory(romsRoot, nextSubDir, nextEntries))
    {
      currentSubDir = nextSubDir;
      entries.swap(nextEntries);
      selected = 0;
      scrollOffset = 0;
    }
  };

  while (!inputDone && !inputCancel && !done)
  {
    SDL_UpperBlit(CvScreen, NULL, WindowSurface, &CvRect);

    SDL_Rect outerRect = { 10, 40, 300, 160 };
    SDL_Rect innerRect = { 12, 42, 296, 156 };
    SDL_FillRect(WindowSurface, &outerRect, SDL_MapRGB(WindowSurface->format, 255, 255, 255));
    SDL_FillRect(WindowSurface, &innerRect, SDL_MapRGB(WindowSurface->format, 0, 31, 63));

    std::string header = currentSubDir.empty()
                             ? "SELECT ROM:"
                             : ("ROM: /" + toUpperString(currentSubDir));
    header = fitTextToWidth(font, header, 276, !currentSubDir.empty());
    drawString(WindowSurface, font, 20, 50, "%s", header.c_str());

    int entryCount = static_cast<int>(entries.size());
    for (int i = 0; i < maxVisible && (i + scrollOffset) < entryCount; i++) {
      int idx = i + scrollOffset;
      const RomBrowserEntry &entry = entries[idx];

      std::string displayName = entry.isDir
                                    ? ("[" + toUpperString(entry.name) + "]")
                                    : toUpperString(entry.name);
      displayName = fitTextToWidth(font, displayName, 276);

      if (idx == selected) {
        SDL_Rect selRect = { 15, 70 + i * 12, 280, 11 };
        SDL_FillRect(WindowSurface, &selRect, SDL_MapRGB(WindowSurface->format, 0x7f, 0x7f, 0x3f));
      }
      drawString(WindowSurface, font, 20, 70 + i * 12, "%s", displayName.c_str());
    }

    PresentScreen();

    SDL_Event ev;
    while (SDL_PollEvent(&ev))
    {
      if (ev.type == SDL_QUIT)
      {
        done = true;
        inputCancel = true;
      }
      else if (ev.type == SDL_KEYDOWN)
      {
        int count = static_cast<int>(entries.size());
        switch (ev.key.keysym.sym)
        {
          case SDLK_RETURN:
          case SDLK_KP_ENTER:
            if (selected >= 0 && selected < count)
            {
              const RomBrowserEntry &entry = entries[selected];
              if (entry.isParent)
              {
                navigateUp();
              }
              else if (entry.isDir)
              {
                enterDirectory(entry.name);
              }
              else
              {
                selectedRomPath = buildDirPath(romsRoot, currentSubDir) + "/" + entry.name;
                lastSubDir = currentSubDir;
                inputDone = true;
              }
            }
            break;
          case SDLK_RIGHT:
            if (selected >= 0 && selected < count &&
                entries[selected].isDir && !entries[selected].isParent)
            {
              enterDirectory(entries[selected].name);
            }
            break;
          case SDLK_BACKSPACE:
          case SDLK_LEFT:
            navigateUp();
            break;
          case SDLK_ESCAPE:
            inputCancel = true;
            break;
          case SDLK_UP:
            if (selected > 0) {
              selected--;
              if (selected < scrollOffset) scrollOffset = selected;
            }
            break;
          case SDLK_DOWN:
            if (selected < count - 1) {
              selected++;
              if (selected >= scrollOffset + maxVisible) scrollOffset = selected - maxVisible + 1;
            }
            break;
          case SDLK_PAGEUP:
            if (selected > 0) {
              selected -= maxVisible;
              if (selected < 0) selected = 0;
              if (selected < scrollOffset) scrollOffset = selected;
            }
            break;
          case SDLK_PAGEDOWN:
            if (selected < count - 1) {
              selected += maxVisible;
              if (selected >= count) selected = count - 1;
              if (selected >= scrollOffset + maxVisible) scrollOffset = selected - maxVisible + 1;
            }
            break;
        }
      }
    }
    SDL_Delay(16);
  }

  if (inputDone && !done)
  {
    size_t copyLen = selectedRomPath.size();
    if (copyLen >= sizeof(RomName)) copyLen = sizeof(RomName) - 1;
    memcpy(RomName, selectedRomPath.c_str(), copyLen);
    RomName[copyLen] = '\0';
    if (createCvMemory(cvMemory, BiosName, selectedRomPath.c_str()))
    {
      reset6502();
    }
    else
    {
      SDL_UpperBlit(CvScreen, NULL, WindowSurface, &CvRect);
      SDL_Rect outerRect = { 10, 90, 300, 70 };
      SDL_Rect innerRect = { 12, 92, 296, 66 };
      SDL_FillRect(WindowSurface, &outerRect, SDL_MapRGB(WindowSurface->format, 255, 0, 0));
      SDL_FillRect(WindowSurface, &innerRect, SDL_MapRGB(WindowSurface->format, 63, 0, 0));
      drawString(WindowSurface, font, 20, 98, "LOAD ERROR!");
      drawString(WindowSurface, font, 20, 118, "Press any key to return...");
      PresentScreen();
      bool keyPressed = false;
      while (!keyPressed && !done)
      {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
        {
          if (ev.type == SDL_QUIT) done = true;
          else if (ev.type == SDL_KEYDOWN) keyPressed = true;
        }
        SDL_Delay(16);
      }
    }
  }
}
