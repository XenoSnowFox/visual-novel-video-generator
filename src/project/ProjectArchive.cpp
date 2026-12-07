#include <sstream>

#include "project/ProjectArchive.hpp"

vnvg::project::ProjectArchive::ProjectArchive(
    const std::filesystem::path &arFilename)
    : mFilename(arFilename) {}

bool vnvg::project::ProjectArchive::exists() const {
  return vnvg::storage::ZipArchive2::exists(this->mFilename);
}

vnvg::project::ProjectArchiveError
vnvg::project::ProjectArchive::editProjectManifest(
    const std::function<void(vnvg::project::ProjectManifest &)> &arCallback) {
  if (!this->exists()) {
    return vnvg::project::ProjectArchiveError::FILE_DOES_NOT_EXIST;
  }

  // open the zip archive
  vnvg::storage::WriteableZipArchive zipArchive(this->mFilename);

  // read the existing entry
  std::stringstream manifestStream;
  if (zipArchive.readEntry("manifest", manifestStream) !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }

  vnvg::project::ProjectManifest projectManifest(manifestStream);
  arCallback(projectManifest);

  std::ostringstream outStream(std::ios::binary);
  outStream << projectManifest;
  if (zipArchive.deleteEntry("manifest") !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }
  if (zipArchive.writeEntry("manifest", outStream.str()) !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }

  return vnvg::project::ProjectArchiveError::NONE;
}