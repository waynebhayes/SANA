# Scripts
## create_shadow.py

`__create_shadow.py__` requires 4 arguments: `--networks`, `--runs`, `--shadow-nodes`,
`--directory`
### How To Run
Here is an example of running the script: 
`python3 create_shadow.py -n graph1.gw graph2.el -r 4 -s 20 -d /tmp/example run`

Here we specified two graphs, graph1.gw and graph2.el. Then we add `-r 4` because we expect
to run SANA 4 times. graph1.gw has 8 nodes, while graph2.el has 20 nodes; so `--shadow-nodes`/`-s`
must be 20.
### `--networks`/`-n`
Commandline argument can either be specified as `-n` or `--networks`. Arguments listed
after `-n`/`--networks` must be valid filenames and must be in LEDA format (.gw) or
edgelist format (.el).

### `--runs`/`-r`
Number of runs you plan to do. Argument must be an integer.
### `--shadow-nodes`/`-s`
Number of shadow nodes in the graph. It is the largest number of nodes that any graph 
specified in `--networks`.
### `--directory`/'-d'
Directory to scan continuously for new alignment files. New alignment files must be titled 
[network_name]_x.align, where [network_name] refers to a network file specified in
`--networks`/`-n`



## importance_single.cpp

Computes the HubAlign style Importance of every node in a single network: the same per network scores SANA uses to build its Importance similarity files (`-importance 1`). It is a standalone port of `getImportances` in `src/measures/localMeasures/Importance.cpp` and needs no SANA code.

### How To Compile and Run
~~~
g++ -O2 -std=c++11 -Wall -o importance_single importance_single.cpp
./importance_single network.el [numShuffles=30] [rngSeed] > network-importance.txt
~~~
Output is one `name<TAB>importance` line per node, scaled so the highest score is 1. The RNG seed is printed to stderr so a run can be repeated exactly.

### Matching SANA
It follows SANA's Importance as of the keep weights fix (PR #213): nodes with original degree 10 or less are removed, removed nodes keep their weights, and scores are divided by their maximum and averaged over random shuffles of node order (30 by default). On AThaliana (BioGRID 3.0.064) its scores differ from SANA's by 0.0003 on average (maximum 0.010), which is within the run to run noise of the shuffles. If `Importance.cpp` changes, update this file to match.
