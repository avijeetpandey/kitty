#ifndef KITTY_SOURCE_LOCATION_H
#define KITTY_SOURCE_LOCATION_H

namespace kitty {

/**
 * @brief Represents a position in the source code (1-based line and column).
 * Used for error reporting and debugger source mapping.
 */
struct SourceLocation {
    int line{1};
    int column{1};
};

}  // namespace kitty

#endif  // KITTY_SOURCE_LOCATION_H
