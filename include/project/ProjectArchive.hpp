#pragma once

#include <filesystem>
#include <functional>
#include <memory>

#include "project/ProjectArchiveError.hpp"
#include "project/ProjectArchiveTransaction.hpp"
#include "storage/ZipArchive.hpp"

namespace vnvg::project {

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

  ProjectArchiveError create(bool aOverwriteExisting);

  ProjectArchiveError
  transaction(std::function<ProjectArchiveError(ProjectArchiveTransaction &)>
                  aCallback);

private:
  /**
   * @brief Underlying ZIP archive backing this project file.
   */
  vnvg::storage::ZipArchive mZipArchive;
};

} // namespace vnvg::project