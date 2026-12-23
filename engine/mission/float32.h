// The original keeps its timers in 32-bit floats and compares them unrounded. The engine stores times as double and
// states here where a value gets the original's rounding, so seeded runs stay the same tick for tick.
#pragma once

namespace restta::mission {

// value rounded to the nearest 32-bit float. One +, -, * or / of two such values, rounded again, gives exactly what
// the same operation in float gives.
inline double float32(double value) {
    return static_cast<double>(static_cast<float>(value));
}

}  // namespace restta::mission
