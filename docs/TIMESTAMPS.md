# Git timestamp experiment

This repository was built to exercise Git's handling of author and committer
timestamps. The two are independent fields:

- **Author date** records when the work was conceived and is what GitHub uses
  to place a commit on the contribution calendar.
- **Committer date** records when the commit was actually created and is what
  `git log` shows by default in its default format.

Several commits in this history deliberately have different author and
committer dates to simulate patches authored on one day and committed later.
Inspect them with:

```sh
git log --format=fuller
```

The helper `scripts/verify_history.py` prints both dates for every commit,
summarises the distribution by year and month, and fails if any commit lands
on an excluded date.

## GitHub contribution caveats

GitHub only counts commits on the default branch (`main` here) whose author
email is linked to the account. Old commits appear when browsing past years of
the contribution graph rather than in the current 365-day window. A commit
with a future committer date may be omitted from the graph until the clock
catches up.
