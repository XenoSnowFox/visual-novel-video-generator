#include <sstream>

#include "project/ProjectArchive.hpp"

vnvg::project::ProjectArchive::ProjectArchive(
    const std::filesystem::path &arFilename)
    : mZipArchive(arFilename) {}

bool vnvg::project::ProjectArchive::exists() const {
  return this->mZipArchive.exists();
}

vnvg::project::ProjectArchiveError
vnvg::project::ProjectArchive::editProjectManifest(
    const std::function<void(vnvg::project::ProjectManifest &)> &arCallback) {
  if (!this->exists()) {
    return vnvg::project::ProjectArchiveError::FILE_DOES_NOT_EXIST;
  }

  // open the zip file
  std::stringstream manifestStream;
  if (this->mZipArchive.readEntry("manifest", manifestStream) !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }

  vnvg::project::ProjectManifest projectManifest(manifestStream);
  arCallback(projectManifest);

  std::ostringstream outStream(std::ios::binary);
  outStream << projectManifest;
  if (this->mZipArchive.deleteEntry("manifest") !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }
  if (this->mZipArchive.writeEntry("manifest", outStream.str()) !=
      vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }

  return vnvg::project::ProjectArchiveError::NONE;
}