git init

git add . 
git commit -m "Initial commit: add source files and README"

git branch feature
git checkout feature

git checkout -b feature

git add utils.c
git commit -m "Add add() function to utils.c"
git checkout main

git merge feature
