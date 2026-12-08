#include <sstream>

#include "project/ProjectArchive.hpp"
#include "storage/ZipArchiveTransaction.hpp"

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

  if (this->mZipArchive.transaction(
          [arCallback](vnvg::storage::ZipArchiveTransaction &arTransaction) {
            // read the existing entry
            vnvg::storage::ZipArchiveError err;
            std::stringstream manifestStream;

            err = arTransaction.readEntry("manifest", manifestStream);
            if (err != vnvg::storage::ZipArchiveError::NONE) {
              return err;
            }

            vnvg::project::ProjectManifest projectManifest(manifestStream);
            arCallback(projectManifest);

            std::ostringstream outStream(std::ios::binary);
            outStream << projectManifest;
            err = arTransaction.deleteEntry("manifest");
            if (err != vnvg::storage::ZipArchiveError::NONE) {
              return err;
            }

            err = arTransaction.writeEntry("manifest", outStream.str());
            if (err != vnvg::storage::ZipArchiveError::NONE) {
              return err;
            }

            return vnvg::storage::ZipArchiveError::NONE;
          }) != vnvg::storage::ZipArchiveError::NONE) {
    return vnvg::project::ProjectArchiveError::UNKNOWN;
  }

  return vnvg::project::ProjectArchiveError::NONE;
}