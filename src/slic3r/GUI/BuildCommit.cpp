#include "BuildCommit.hpp"
#include "git_commit_hash.h"

namespace Slic3r { namespace GUI {

const char *const build_commit_hash  = GIT_COMMIT_HASH;
const char *const build_commit_label = GIT_COMMIT_HASH GIT_COMMIT_SUFFIX;

const char *const fork_name    = "BetterOrca";
const char *const fork_version = "v" BETTERORCA_VERSION;

}} // namespace Slic3r::GUI
