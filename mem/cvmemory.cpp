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

//************************************************************************
// createCvMemory
//
// Funzione per inizializzare la memoria della CreatiVision con il bios
// e la rom del gioco
//
//************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "cvmemory.h"

int loadRom(const char *Filename, BYTE *Rom, size_t MaxSize)
{
   FILE *fRom = fopen(Filename, "rb");
   if (fRom == NULL)
      return -1;

   if (fseek(fRom, 0, SEEK_END) != 0)
   {
      fclose(fRom);
      return -1;
   }

   long fileSize = ftell(fRom);
   if (fileSize < 0 || static_cast<size_t>(fileSize) > MaxSize)
   {
      fclose(fRom);
      return (fileSize > 0) ? -2 : -1;
   }

   if (fseek(fRom, 0, SEEK_SET) != 0)
   {
      fclose(fRom);
      return -1;
   }

   size_t bytesRead = fread(Rom, 1, static_cast<size_t>(fileSize), fRom);
   fclose(fRom);

   if (bytesRead != static_cast<size_t>(fileSize))
      return -1;

   return static_cast<int>(fileSize);
}

static bool hasValidCvHeader(const BYTE *Rom, size_t RomSize, size_t EndOff)
{
   if (EndOff < 0x18 || EndOff > RomSize)
      return false;

   WORD rst = static_cast<WORD>(Rom[EndOff - 0x18] | (Rom[EndOff - 0x17] << 8));
   const BYTE *vdp = &Rom[EndOff - 0x10];
   WORD nmi = static_cast<WORD>(Rom[EndOff - 0x04] | (Rom[EndOff - 0x03] << 8));

   // Verifica bitmask dei registri TMS9918 (R0..R6) e validita' dei vettori BIOS/cartuccia
   if ((vdp[0] & 0xFC) != 0) return false;
   if ((vdp[1] & 0x80) == 0) return false;
   if ((vdp[2] & 0xF0) != 0) return false;
   if ((vdp[4] & 0xF8) != 0) return false;
   if ((vdp[5] & 0x80) != 0) return false;
   if ((vdp[6] & 0xF8) != 0) return false;

   if (nmi == 0xF808)
      return (rst >= 0x4000 && rst < 0xC000);

   return (nmi >= 0x4000 && nmi < 0xC000);
}

int createCvMemory(BYTE *Memory, const char *BiosFile, const char *RomFile)
{
   //****************
   // Setup del Bios
   //****************

   std::vector<BYTE> Bios(0x0800);
   std::vector<BYTE> Rom(0x8000);
   long BiosSize;
   long RomSize;

   //***************************
   // Carico il bios e la Rom
   //***************************

   if ((BiosSize = loadRom(BiosFile, Bios.data(), Bios.size())) != 0x0800)
   {
      printf("Errore nel caricamento del BIOS %s\n", BiosFile);
      return 0;
   }
   if ((RomSize = loadRom(RomFile, Rom.data(), Rom.size())) < 0)
   {
      printf("Errore nel caricamento della ROM %s\n", RomFile);
      return 0;
   }

   // Verifico che la dimensione della ROM sia supportata prima di alterare Memory
   switch (RomSize)
   {
   case 0x1000:
   case 0x1800:
   case 0x2000:
   case 0x2800:
   case 0x3000:
   case 0x4000:
   case 0x4800:
   case 0x8000:
      break;
   default:
      printf("Dimensione della ROM %s non riconosciuta (%ld byte / 0x%lx).\n", RomFile, RomSize, static_cast<unsigned long>(RomSize));
      return 0;
   }

   // Azzero la memoria per garantire un cold boot pulito (anche su hot-load da menu)
   memset(Memory, 0, 0x10000);

   //***************************
   // Setto le copie del BIOS
   //***************************

   for (int Bank = 0xc000; Bank <= 0xf800; Bank += 0x800)
      memcpy(&Memory[Bank], Bios.data(), 0x0800);

   switch (RomSize)
   {
   case 0x1000: // Rom da 4K (Dimensione: 0x1000)
      memcpy(&Memory[0x9000], &Rom[0x0000], 0x1000);
      memcpy(&Memory[0xB000], &Rom[0x0000], 0x1000);
      break;

   case 0x1800: // Rom da 6K
      if (hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x1000))
      {
         // Primi 4K (header a 0x0FE8-0x0FFF) mappati su 0xB000-0xBFFF e specchiati su 0x9000-0x9FFF
         memcpy(&Memory[0x9000], &Rom[0x0000], 0x1000);
         memcpy(&Memory[0xB000], &Rom[0x0000], 0x1000);

         // Ultimi 2K (0x1000-0x17FF) specchiati su 0x8000-0x8FFF e 0xA000-0xAFFF
         memcpy(&Memory[0x8000], &Rom[0x1000], 0x0800);
         memcpy(&Memory[0x8800], &Rom[0x1000], 0x0800);
         memcpy(&Memory[0xA000], &Rom[0x1000], 0x0800);
         memcpy(&Memory[0xA800], &Rom[0x1000], 0x0800);
      }
      else
      {
         // Formato 2K + 4K: primi 2K copiati e specchiati, poi 4K su 0x8800 e 0xA800
         memcpy(&Memory[0x9000], &Rom[0x0000], 0x0800);
         memcpy(&Memory[0x9800], &Rom[0x0000], 0x0800);
         memcpy(&Memory[0xB000], &Rom[0x0000], 0x0800);
         memcpy(&Memory[0xB800], &Rom[0x0000], 0x0800);

         memcpy(&Memory[0x8800], &Rom[0x0800], 0x1000);
         memcpy(&Memory[0xA800], &Rom[0x0800], 0x1000);
      }
      break;

   case 0x2000: // Rom da 8K (Dimensione: 0x2000)
      memcpy(&Memory[0x8000], &Rom[0x0000], 0x2000);
      memcpy(&Memory[0xA000], &Rom[0x0000], 0x2000);
      break;

   case 0x2800: // Rom da 10K
      // Primi 8K (Dimensione: 0x2000) su CS0 (0x8000-0xBFFF)
      memcpy(&Memory[0x8000], &Rom[0x0000], 0x2000);
      memcpy(&Memory[0xA000], &Rom[0x0000], 0x2000);

      // Ultimi 2K (Dimensione: 0x0800, da 0x2000 a 0x27FF) specchiati sull'intera area CS1 (0x4000-0x7FFF)
      memcpy(&Memory[0x4000], &Rom[0x2000], 0x0800);
      memcpy(&Memory[0x4800], &Memory[0x4000], 0x0800);
      memcpy(&Memory[0x5000], &Memory[0x4000], 0x1000);
      memcpy(&Memory[0x6000], &Memory[0x4000], 0x2000);
      break;

   case 0x3000: // Rom da 12K
      if (!hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x2000) &&
          hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x3000))
      {
         // Formato lineare 12K mappato direttamente su 0x9000-0xBFFF
         memcpy(&Memory[0x9000], &Rom[0x0000], 0x3000);
      }
      else
      {
         // Primi 8K (Dimensione: 0x2000) su CS0
         memcpy(&Memory[0x8000], &Rom[0x0000], 0x2000);
         memcpy(&Memory[0xA000], &Rom[0x0000], 0x2000);

         // Ultimi 4K (Dimensione: 0x1000, da 0x2000 a 0x2FFF) su CS1 (0x5000 e 0x7000)
         memcpy(&Memory[0x5000], &Rom[0x2000], 0x1000);
         memcpy(&Memory[0x7000], &Rom[0x2000], 0x1000);
      }
      break;

   case 0x4000: // Rom da 16K (Dimensione: 0x4000)
      if (!hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x2000) &&
          hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x4000))
      {
         // Formato lineare 16K su 0x8000-0xBFFF
         memcpy(&Memory[0x8000], &Rom[0x0000], 0x4000);
      }
      else
      {
         // Formato standard 2x8K (FunnyMu): primi 8K su 0xA000-0xBFFF, secondi 8K su 0x8000-0x9FFF
         memcpy(&Memory[0xA000], &Rom[0x0000], 0x2000);
         memcpy(&Memory[0x8000], &Rom[0x2000], 0x2000);
      }
      break;

   case 0x4800: // Rom da 18K
      // 1. Copia i 16K principali su 0x8000-0xBFFF (swapped 2x8K o lineare)
      if (hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x2000) &&
          !hasValidCvHeader(Rom.data(), static_cast<size_t>(RomSize), 0x4000))
      {
         memcpy(&Memory[0xA000], &Rom[0x0000], 0x2000);
         memcpy(&Memory[0x8000], &Rom[0x2000], 0x2000);
      }
      else
      {
         memcpy(&Memory[0x8000], &Rom[0x0000], 0x4000);
      }

      // 2. Copia i 2K extra a 0x4000 e specchia sull'intera area CS1 (0x4000-0x7FFF)
      memcpy(&Memory[0x4000], &Rom[0x4000], 0x0800);
      memcpy(&Memory[0x4800], &Memory[0x4000], 0x0800); // Raddoppia a 4K (fino a 0x4FFF)
      memcpy(&Memory[0x5000], &Memory[0x4000], 0x1000); // Raddoppia a 8K (fino a 0x5FFF)
      memcpy(&Memory[0x6000], &Memory[0x4000], 0x2000); // Raddoppia a 16K (fino a 0x7FFF)
      break;

   case 0x8000: // Rom da 32K (Dimensione: 0x8000)
      // Mappatura lineare completa su CS1 + CS0 (0x4000-0xBFFF)
      memcpy(&Memory[0x4000], &Rom[0x0000], 0x8000);
      break;

   default:
      return 0;
   }

   return 1;

} // Fine Costruttore di memoria
