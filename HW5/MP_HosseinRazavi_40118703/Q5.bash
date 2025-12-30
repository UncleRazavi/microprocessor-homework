git restore main.c
git restore --staged main.c


git log --oneline
git revert <BAD_COMMIT_SHA>


git reset --soft HEAD~1
git reset --mixed HEAD~1
git reset --hard HEAD~1
