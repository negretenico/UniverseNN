## Writeup

I bench marked and showed that the issue was with false sharing because data is stored on the cache line. That kinda sucks because the real issue comes down to the algorithm that we used. The algorith we oringally used was a pariwise O(n^2) but our new alrogithm was O(nlog(n))
