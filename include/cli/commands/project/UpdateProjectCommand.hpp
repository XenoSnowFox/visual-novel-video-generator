#pragma once

#include <optional>
#include <string>

#include "cli/CommandProcessor.hpp"
#include "cli/commands/ProjectCommand.hpp"

namespace vnvg::cli::commands::project {

/**
 * @brief Updates metadata stored in an existing project archive.
 *
 * The command accepts a project archive filename and an optional `--name`
 * argument. Details are only modified and saved when their corresponding
 * option is provided.
 */
class UpdateProjectCommand : public vnvg::cli::CommandProcessor {

public:
  /**
   * @brief Constructs the update-project command and registers its options and
   * positional arguments.
   *
   * @param apParentCommand Non-owning parent command. The parent must outlive
   * this command.
   */
  UpdateProjectCommand(ProjectCommand *apParentCommand);

protected:
  /**
   * @brief Applies any provided project updates to the target archive.
   *
   * When no update options are provided, the archive is left untouched and `0`
   * is returned.
   *
   * @return `0` on success, or `1` when the archive cannot be updated.
   */
  int executeCommand() const override;

private:
  /**
   * @brief Optional new project name supplied via `--name`.
   *
   * Remains disengaged when `--name` is not provided, in which case the stored
   * project name is not modified.
   */
  std::optional<std::string> mProjectName;

  /**
   * @brief Filesystem path to the project archive to update.
   *
   * Populated through the registered positional-argument callback before
   * command execution.
   */
  std::optional<std::string> mFilename;
};

} // namespace vnvg::cli::commands::project
