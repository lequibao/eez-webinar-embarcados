---
name: File Placement Preference
description: User wants all agent support files inside the workspace .claude folder, not in global paths
type: feedback
---

All agent support files (memory, config, context) must be placed inside the workspace `.claude/` folder, not in the global user profile directory.

**Why:** User prefers keeping project-specific files within the workspace for portability and visibility.
**How to apply:** When creating memory files, config, or any support files, always use the `.claude/` directory inside the project root.
