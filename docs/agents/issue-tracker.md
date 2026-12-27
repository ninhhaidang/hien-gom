# GitHub Issues

Issues and specs live in `ninhhaidang/hien-gom`. Run `gh` inside the clone so it can infer the repository from the Git remote.

## Common operations

- Publish a ticket or spec with `gh issue create --title "..." --body-file -`. Pass multiline Markdown on stdin.
- Fetch a ticket with `gh issue view <number> --json title,body,state,labels,comments`.
- List open issues with `gh issue list --state open --json number,title,body,labels,comments`. Add `--label` to filter by role.
- Comment with `gh issue comment <number> --body "..."`.
- Change labels with `gh issue edit <number> --add-label "..." --remove-label "..."`.
- Close with `gh issue close <number> --comment "..."`.

**PRs as a request surface: no.**

## Wayfinding operations

- Keep notes, decisions and open questions in one map issue labelled `wayfinder:map`.
- Link tickets as sub-issues. If unavailable, use a task list in the map and start each ticket with `Part of #<map>`.
- Label each ticket `wayfinder:research`, `wayfinder:prototype`, `wayfinder:grilling` or `wayfinder:task`.
- Record blockers with GitHub issue dependencies using the blocker's numeric database ID. If unavailable, add `Blocked by: #<n>` to the ticket body.
- Choose the first open, unassigned ticket in map order with no open blockers. Claim it with `gh issue edit <number> --add-assignee @me`.
- Comment with the answer, close the ticket and add a summary and link to the map's decisions.
