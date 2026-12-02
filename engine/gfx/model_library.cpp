// Modellbibliothek (Belege im Header). Paket w5-modellbib.
#include "gfx/model_library.h"

#include "core/files.h"
#include "data/blob.h"
#include "gfx/texture_registry.h"

#include <utility>

namespace restta::gfx {

namespace {

char lower_ascii(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; }

}  // namespace

bool model_name_equal(std::string_view a, std::string_view b) {
    // _strnicmp: bis zum ersten Unterschied, zum Ende einer Zeichenkette oder nach n Zeichen.
    for (size_t i = 0; i < kModelNameCompareChars; ++i) {
        const char ca = i < a.size() ? a[i] : '\0';
        const char cb = i < b.size() ? b[i] : '\0';
        if (lower_ascii(ca) != lower_ascii(cb)) return false;
        if (ca == '\0') return true;
    }
    return true;
}

ModelLibrary::ModelLibrary(const files::FileSystem& fs, MaterialTextureLookup lookup, LowResSwitch low_res)
    : fs_(fs), lookup_(std::move(lookup)), low_res_(std::move(low_res)) {}

ModelLibrary::~ModelLibrary() = default;

Status ModelLibrary::load_shared(Diagnostics* diag) {
    if (shared_) return Ok{};
    auto pools = assets::load_key_pools(fs_);
    if (!pools) return Error{"Schlüsselpools: " + pools.error()};
    auto materials = assets::load_materials(fs_);
    if (!materials) return Error{"Materialliste: " + materials.error()};
    if (diag && materials->paths.empty()) diag->push_back({0, "materials", "Materialliste ohne Einträge"});
    set_shared(pools.take(), materials.take());
    return Ok{};
}

void ModelLibrary::set_shared(assets::KeyPools pools, assets::MaterialNames materials) {
    pools_ = std::move(pools);
    materials_ = std::move(materials);
    shared_ = true;
}

render::TextureId ModelLibrary::lookup_texture(const std::string& path) const {
    if (!lookup_) return render::kNoTexture;
    // Ohne Schalter bildet die Bibliothek den Namen selbst, wie texture_get_id_10011450 bei gesetztem Schalter.
    if (low_res_models_ && !low_res_) return lookup_(low_res_name(path));
    return lookup_(path);
}

Result<ModelId> ModelLibrary::load(std::string_view path, float scale, Diagnostics* diag) {
    // ORIGINAL: ein schon geladenes Modell kommt unverändert zurück, auch mit anderem Maßstab (0x5344a0 sucht vor dem
    // Laden nur nach dem Namen; Test "gfx: Modell Maßstab des ersten Ladens").
    if (const ModelId found = find(path); found != kNoModel) return found;
    if (!shared_) {
        if (Status st = load_shared(diag); !st) return Error{st.error()};
    }

    LoadedModel lm;
    lm.name = data::model_name_for(path);
    lm.file = data::pdo_path_for(path);
    lm.scale = scale;
    auto bytes = fs_.read_all(lm.file);
    if (!bytes) return Error{"SPW_PACKDOBJ_LoadObjectFile(): Fail to open file " + lm.file};  // 0x5ac9d4
    auto model = assets::parse_pdo(*bytes);
    if (!model) return Error{lm.file + ": " + model.error()};
    lm.model = model.take();
    // ABWEICHUNG: Das Original prüft die Verweise nicht und liest außerhalb der Pools bzw. der Materialliste.
    if (Status st = assets::check_references(lm.model, pools_.pos.size(), pools_.rot.size(), materials_.paths.size());
        !st) {
        return Error{lm.file + ": " + st.error()};
    }
    // ABWEICHUNG: Das Original sucht mit dem Dateinamen nach dem Namen im Kopf (+0x04); weicht er ab, lädt es die Datei
    // bei jedem Aufruf neu in einen weiteren Platz. Hier zählt der Dateiname; in allen 322 Dateien der Installation sind
    // beide gleich (Test "gfx: alle Modelle der Installation"), die Abweichung kommt als Diagnose.
    if (diag && !model_name_equal(lm.name, lm.model.name)) {
        diag->push_back({0, "pdo-name", lm.file + ": Name im Kopf \"" + lm.model.name + "\" weicht vom Dateinamen ab"});
    }
    assets::apply_scale(lm.model, scale);

    // Materialtexturen in der Reihenfolge von 0x5340e0 (Abschnitt, Knoten, Dreieck); je Material eine Anfrage, das
    // Register entdoppelt ohnehin, die Reihenfolge der vergebenen Kennungen bleibt gleich.
    lm.material_textures.assign(materials_.paths.size(), render::kNoTexture);
    std::vector<bool> asked(materials_.paths.size(), false);
    bool saved = false;
    if (low_res_models_ && low_res_) saved = low_res_(true);
    for (const assets::PdoLevel& level : lm.model.levels) {
        for (const assets::PdoNode& node : level.nodes) {
            for (const assets::PdoTriangle& t : node.triangles) {
                if (asked[t.material]) continue;
                asked[t.material] = true;
                lm.material_textures[t.material] = lookup_texture(materials_.paths[t.material]);
                if (diag && lm.material_textures[t.material] == render::kNoTexture) {
                    diag->push_back({0, "pdo-texture", lm.file + ": keine Textur für Material " +
                                                           std::to_string(t.material) + " (" +
                                                           materials_.paths[t.material] + ")"});
                }
            }
        }
    }
    if (low_res_models_ && low_res_) low_res_(saved);

    models_.push_back(std::make_unique<LoadedModel>(std::move(lm)));
    return static_cast<ModelId>(models_.size() - 1);
}

ModelId ModelLibrary::find(std::string_view name_or_path) const {
    const std::string name = data::model_name_for(name_or_path);
    for (size_t i = 0; i < models_.size(); ++i) {
        if (models_[i] && model_name_equal(name, models_[i]->name)) return static_cast<ModelId>(i);
    }
    return kNoModel;
}

const LoadedModel* ModelLibrary::get(ModelId id) const {
    if (id < 0 || static_cast<size_t>(id) >= models_.size()) return nullptr;
    return models_[static_cast<size_t>(id)].get();
}

bool ModelLibrary::set_models_low_res(bool on) {
    const bool old = low_res_models_;
    low_res_models_ = on;
    return old;
}

bool ModelLibrary::release(ModelId id) {
    if (id < 0 || static_cast<size_t>(id) >= models_.size() || !models_[static_cast<size_t>(id)]) return false;
    models_[static_cast<size_t>(id)].reset();
    return true;
}

size_t ModelLibrary::release_all() {
    size_t n = 0;
    for (auto& m : models_) {
        if (m) {
            m.reset();
            ++n;
        }
    }
    return n;
}

size_t ModelLibrary::size() const {
    size_t n = 0;
    for (const auto& m : models_) n += m ? 1 : 0;
    return n;
}

}  // namespace restta::gfx
