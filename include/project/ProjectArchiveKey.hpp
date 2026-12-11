#pragma once

#include <string>

namespace vnvg::project {
/**
 * @brief Defines archive keys for project metadata.
 */
enum ProjectArchiveKey {
  /**
   * @brief Identifies the project name metadata entry.
   */
  PROJECT_NAME
};

static std::string getProjectArchiveKeyString(const ProjectArchiveKey &arKey) {
  switch (arKey) {
  case ProjectArchiveKey::PROJECT_NAME:
    return "project/name";

  default:
    return "";
  }
}
} // namespace vnvg::project
