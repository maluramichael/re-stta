// Gemeinsames Fehlermodell der Engine (docs/engine/architektur.md, Abschnitt Fehler).
//
// - Parser und Lader werfen nicht und brechen nicht ab. Sie liefern Result<T>: Wert oder Fehlertext.
// - Was ein Parser übersteht (fehlende Zeile, kaputter Wert mit Vorgabe), geht als Diagnostic in eine Liste,
//   die der Aufrufer ins Log schreibt. code ist eine kurze Kennung (z.B. die Kennung der Original-Logzeile),
//   damit restta.log gegen btlog.log des Originals verglichen werden kann.
#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta {

struct Error {
    std::string text;
};

struct Diagnostic {
    int line = 0;       // 1-basiert, 0 = ohne Zeile
    std::string code;   // kurze Kennung, leer erlaubt
    std::string text;   // lesbarer Text
};
using Diagnostics = std::vector<Diagnostic>;

template <typename T>
class Result {
public:
    Result(T value) : value_(std::move(value)) {}         // NOLINT: implizit gewollt (return wert;)
    Result(Error error) : error_(std::move(error.text)) {}  // NOLINT: implizit gewollt (return Error{"..."};)

    bool ok() const { return value_.has_value(); }
    explicit operator bool() const { return ok(); }

    T& value() { return *value_; }
    const T& value() const { return *value_; }
    T* operator->() { return &*value_; }
    const T* operator->() const { return &*value_; }
    T& operator*() { return *value_; }
    const T& operator*() const { return *value_; }
    // Wert herausnehmen (danach ist das Ergebnis leer).
    T take() { return std::move(*value_); }

    const std::string& error() const { return error_; }

private:
    std::optional<T> value_;
    std::string error_;
};

// Ergebnis ohne Wert.
struct Ok {};
using Status = Result<Ok>;

}  // namespace restta
