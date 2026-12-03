// Engine-Seite des Filmbildschirms (Kopf in movie_output.h).
//
// Stand der Vorbereitung von Welle 7: Platzhalter des Pakets w7-film. start liefert false, der Filmbildschirm schreibt
// dann "Video übersprungen" und endet (Verhalten wie Entscheidung 13.3, bis der Filmspieler fertig ist).
#include "app/movie_output.h"

namespace restta::app {

struct EngineMovieOutput::Impl {
    const files::FileSystem* fs = nullptr;
    gfx::TextureRegistry* textures = nullptr;
    audio::SoundSystem* sound = nullptr;
};

EngineMovieOutput::EngineMovieOutput(const files::FileSystem& fs, gfx::TextureRegistry* textures,
                                     audio::SoundSystem* sound)
    : impl_(std::make_unique<Impl>()) {
    impl_->fs = &fs;
    impl_->textures = textures;
    impl_->sound = sound;
}

EngineMovieOutput::~EngineMovieOutput() = default;

bool EngineMovieOutput::start(std::string_view path) {
    (void)path;
    return false;
}

bool EngineMovieOutput::tick(float seconds) {
    (void)seconds;
    return false;
}

void EngineMovieOutput::draw(ui::Canvas& canvas) const { (void)canvas; }

void EngineMovieOutput::stop() {}

bool EngineMovieOutput::playing() const { return false; }

}  // namespace restta::app
