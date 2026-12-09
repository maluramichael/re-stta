// Einzelne Bilder der Installation als Textur, für die Porträts der Gesichtertabelle 0x592488 (neuer Zug 0x526d40,
// Soldatenblatt 0x524e90, Nachbesprechung 0x51f080; das Original lädt sie in 0x4aebb0 über den Pfad der Tabelle).
//
// FrontEndHost (front_end.h, eingefroren) und ui::ScreenHost laden nur ganze B2D-Rahmen. Wer als FrontEndHost einzelne
// Bilder laden kann, erbt zusätzlich von dieser Schnittstelle (Engine: app/front_end_host, Test: Attrappe); das Front
// End fragt beim Anlegen danach. Ohne sie bleiben die Rahmen der Porträts leer.
#pragma once

#include "ui/canvas.h"

#include <string_view>

namespace restta::ui::frontend {

class ImageSource {
public:
    ImageSource() = default;
    ImageSource(const ImageSource&) = delete;
    ImageSource& operator=(const ImageSource&) = delete;
    ImageSource(ImageSource&&) = delete;
    ImageSource& operator=(ImageSource&&) = delete;

    // Texturkennung zum Spielpfad (z.B. "Common/ProfileIcons/Male/PIML_0.ppm"), kNoTexture, wenn die Datei fehlt.
    // Der Aufrufer fragt je Bild neu; die Umsetzung merkt sich die Texturen selbst (gfx::TextureRegistry::get_id).
    virtual TextureId image(std::string_view game_path) = 0;

protected:
    ~ImageSource() = default;
};

}  // namespace restta::ui::frontend
