#pragma once

namespace vnvg::storage {
/**
 * @brief Maps archive access modes to the values expected by kuba--/zip.
 */
enum ZipArchiveMode : char {
  /**
   * @brief Opens an archive for reading.
   */
  READ = 'r',

  /**
   * @brief Opens an archive for writing.
   */
  WRITE = 'w',

  /**
   * @brief Opens an archive for appending.
   */
  APPEND = 'a'
};
} // namespace vnvg::storage