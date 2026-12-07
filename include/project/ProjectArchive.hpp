#pragma once

#include <filesystem>
#include <functional>
#include <memory>

#include "project/ProjectManifest.hpp"
#include "storage/ZipArchive.hpp"

namespace vnvg::project {

/**
 * @brief Reports the result of a project archive operation.
 */
enum class ProjectArchiveError {
  /**
   * @brief The operation completed successfully.
   */
  NONE = 0,

  /**
   * @brief An unknown or unexpected operation error occurred.
   */
  UNKNOWN,

  /**
   * @brief The project archive file doesn't exist.
   */
  FILE_DOES_NOT_EXIST,

};

/**
 * @brief Reads and modifies entries stored inside a project archive file.
 *
 * Operations act on the underlying ZIP archive on disk and do not cache the
 * parsed manifest between calls.
 */
class ProjectArchive {
public:
  /**
   * @brief Constructs a project archive wrapper for the given file path.
   *
   * Does not open or validate the archive on construction.
   *
   * @param arFilename Filesystem path to the project archive.
   */
  explicit ProjectArchive(const std::filesystem::path &arFilename);

  /**
   * @brief Determines whether the project archive exists on disk.
   *
   * @return `true` if a filesystem entry exists at the archive path; otherwise
   * `false`.
   */
  bool exists() const;

  /**
   * @brief Reads the project manifest, applies edits via a callback, and saves
   * it back to the archive.
   *
   * Replaces the existing `"manifest"` entry in the archive. Requires the
   * archive to already exist with a valid `"manifest"` entry.
   *
   * @param arCallback Callback invoked with a mutable reference to the parsed
   * manifest.
   * @return `ProjectArchiveError::NONE` on success,
   * `ProjectArchiveError::FILE_DOES_NOT_EXIST` if the archive is missing, or
   * `ProjectArchiveError::UNKNOWN` on read/write failure.
   */
  ProjectArchiveError editProjectManifest(
      const std::function<void(vnvg::project::ProjectManifest &)> &arCallback);

private:
  /**
   * @brief Underlying ZIP archive backing this project file.
   */
  // vnvg::storage::ZipArchive mZipArchive;

  const std::filesystem::path mFilename;
};

} // namespace vnvg::project