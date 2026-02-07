---
name: code-preparation-workflow
description: "Automated Git workflow for preparing development environment before writing new code. Use when Claude needs to sync with upstream, push to origin, create a descriptive feature branch, and prevent code contamination"
---

# Code Preparation Workflow

## Overview

Prepare a clean development environment before writing new code by syncing with upstream master, pushing updates to origin, and creating an isolated feature branch.

## Workflow

### Step 1: Check Remote Configuration

Verify upstream and origin remotes are configured:

```bash
git remote -v
```

If upstream is not configured, add it:

```bash
git remote add upstream <upstream-repo-url>
```

### Step 2: Fetch Latest from Upstream

Fetch the latest changes from upstream master:

```bash
git fetch upstream master
```

### Step 3: Checkout and Update Local Master

Checkout local master branch and merge upstream changes:

```bash
git checkout master
git merge upstream/master
```

Resolve any merge conflicts if they occur before proceeding.

### Step 4: Push to Origin Master

Push the updated master to origin:

```bash
git push origin master
```

### Step 5: Create Feature Branch

Create a new branch with a descriptive name based on the current work:

**Branch naming convention:**
- Use lowercase letters and hyphens
- Format: `type/description` or `feature/description`
- Examples:
  - `feature/add-new-functionality`
  - `fix/resolve-memory-leak`
  - `refactor/optimize-query-performance`
  - `docs/update-readme`

```bash
git checkout -b <branch-name>
```

### Step 6: Verify Branch Status

Confirm the new branch is created and ready for development:

```bash
git status
git branch --show-current
```

## Best Practices

### Branch Naming

- **Be descriptive**: Include what the branch does
- **Use kebab-case**: lowercase with hyphens
- **Keep it concise**: Under 50 characters recommended
- **Include type**: `feature/`, `fix/`, `refactor/`, `docs/`, `test/`

### When to Use This Workflow

Use this workflow before:
- Starting new feature development
- Fixing bugs
- Refactoring code
- Writing documentation
- Creating tests

### Conflict Resolution

If merge conflicts occur in Step 3:
1. Review conflicts carefully
2. Resolve conflicts by editing files
3. Stage resolved files: `git add <resolved-files>`
4. Complete merge: `git commit`
5. Verify build/tests pass before proceeding

## Example Commands

Complete preparation sequence:

```bash
# 1. Check remotes
git remote -v

# 2. Fetch upstream
git fetch upstream master

# 3. Update local master
git checkout master
git merge upstream/master

# 4. Push to origin
git push origin master

# 5. Create feature branch
git checkout -b feature/add-user-authentication

# 6. Verify
git status
git log --oneline -5
```
