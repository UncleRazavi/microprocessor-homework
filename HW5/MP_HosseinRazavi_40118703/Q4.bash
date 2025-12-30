git init
git add .
git commit -m "initial commit"

git checkout -b branchA
# edit main.cpp
git add main.cpp
git commit -m "branchA: change message"

git checkout main
git checkout -b branchB
# edit same lines differently
git add main.cpp
git commit -m "branchB: different change message"

git checkout main
git merge branchA
git merge branchB



<<<<<<< HEAD
printf("Hello from branchA!\n");
=======
printf("Hello from branchB!\n");
>>>>>>> branchB


git add main.cpp
git commit -m "resolve merge conflict between branchA and branchB"
