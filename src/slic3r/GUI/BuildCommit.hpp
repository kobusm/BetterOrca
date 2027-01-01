#pragma once

// Read these rather than including git_commit_hash.h, which changes with every
// commit and rebuilds everything that includes it.

namespace Slic3r { namespace GUI {

// The commit alone, safe to use in a commit URL.
extern const char *const build_commit_hash;

// The same, with "-dirty" when the build had uncommitted changes. Use this
// wherever the build is shown to a person.
extern const char *const build_commit_label;

// The name and version of this fork, for the places that show which app this is.
// SLIC3R_APP_FULL_NAME and SoftFever_VERSION name the OrcaSlicer it is based on.
extern const char *const fork_name;
extern const char *const fork_version; // such as "v1.1.2"

}} // namespace Slic3r::GUI
