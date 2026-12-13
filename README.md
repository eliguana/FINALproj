# SpongeBob Monopoly: Circular Linked List Board Game

This project is a command-line monopoly simulator. I am using a previous circular linked list implentation as the foundation for this project. The rest of this game is built off of other data structures covered in the CS 210 course. 

## Game Goal:

A monopoly game has many moving parts. 
- first we have to load the board. every property on the board is free to buy
- then we decide how many players participate in the game, the user is able to choose between 2 to 6 players. each player is given a starting value of money 
- a standard monopoly board loops until a winner is determined. The clear winner is a determined when only one player is left with money, starving their opponents of all cash and property

## Problem: 

This simulator must be able to loop the board until a winner is determined, keep a live ranking of players, and be able to do an instant lookup of a space by name. 

## Planned Data Structures:

- Circular Linked List: Each property on the board is a node containing a name, an owner, and the next pointer, where the last space points back to the first. 

- Singly Linked List: The SLL will administer a turn log, where after each turn, the sequence of moves and purchases are recorded. This log is printed at the end of the game 

- Queue: FIFO implementation is seen in this game by the queue deciding the turn order of the players. The addPlayer function in this project achieves FIFO by taking the first player and putting them at the back of the queue when their turn is completed. The queue structure relies on the linked list execution because it has already created the nodes needed to connect the pointers in memory.  

- Stack: While not an official monopoly rule, I plan to implement a required feature in the game that forces the player to sell their most recently purchased property when they are unable to pay rent. The game will pop properties from the stack until the player has enough money, leading to potential bankruptcy. 

- Hash Table: One hash table serves to perform instant lookup of a property's name after the game loads. Another hash table will map player names to players, so when someone lands on an owned property, the game will identify that player to pay rent.  

- Binary Search Tree: The BST catalogs each owned property into a tree, where an in-order traversal of the tree gives them in alphabetical order. 

- Heap/ priority queue: Heaps are used to display the player by their networth, where the player with the highest value of money + properties owned is placed first, and the lowest last. 

- Graph: shortcuts will be incorporated into the game where the player is able to perform non-linear jumps "Chum Bucket St" to jail. 

- Dynamic Array: A vector will store the list of players, and serve as the storage for stack & heap. The vector will also hold the buckets of the hash table.  

## Important Project Files

The main source code is in the [`spongebob-monopoly/`](spongebob-monopoly) folder.

| File | Purpose |
| --- | --- |
| [`main.cpp`](spongebob-monopoly/main.cpp) | Program entry point; creates the game, asks for 2-6 players, and runs the turn loop. |
| [`Game.h`](spongebob-monopoly/Game.h) | Coordinates the board, players, turn order, property lookups, turn log, ownership, and ranking. |
| [`CircularBoard.h`](spongebob-monopoly/CircularBoard.h) | Implements the circular linked board that wraps from the final space back to the start. |
| [`Property.h`](spongebob-monopoly/Property.h) | Defines property data such as name, cost, owner, and the next board-space pointer. |
| [`Player.h`](spongebob-monopoly/Player.h) | Defines player data, including money, position, owned properties, and net worth. |
| [`LinkedList.h`](spongebob-monopoly/LinkedList.h) | Generic singly linked list used by the turn log and turn queue. |
| [`Queue.h`](spongebob-monopoly/Queue.h) | Implements FIFO turn order for players. |
| [`Stack.h`](spongebob-monopoly/Stack.h) | Implements the property stack used to sell a player's most recently bought property. |
| [`HashTable.h`](spongebob-monopoly/HashTable.h) | Generic hash table used for fast property-name and player-name lookups. |
| [`BinarySearchTree.h`](spongebob-monopoly/BinarySearchTree.h) | Stores owned properties and prints them alphabetically with an in-order traversal. |
| [`PlayerHeap.h`](spongebob-monopoly/PlayerHeap.h) | Implements a max-heap that ranks players from highest to lowest net worth. |
| [`ShortcutGraph.h`](spongebob-monopoly/ShortcutGraph.h) | Defines bus-route shortcuts that move a player to a new board space. |
| [`tests.cpp`](spongebob-monopoly/tests.cpp) | Contains assertions that test the board, queue, stack, heap, buying, rent, bus, and bankruptcy behavior. |
| [`docs/proposal.pdf`](spongebob-monopoly/docs/proposal.pdf) | Original project proposal and design documentation. |

Compiled files such as `main.exe`, `tests.exe`, `.obj`, `.pdb`, and `.ilk` are generated build outputs. The primary source files are `.cpp` and `.h` files.

## Build Instructions:

Everything is in one folder and the code is header-only, so only `main.cpp` needs to be compiled. Requires a C++ compiler with C++17 support (g++ or clang++).

**VS Code:** open the project folder (File > Open Folder), install the Microsoft "C/C++" extension, then press `Ctrl+Shift+B` (Cmd+Shift+B on Mac) to build. Run the program in the terminal with `./monopoly` (on Windows PowerShell: `.\monopoly`).

**Terminal:**

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o monopoly     # build
./monopoly                                             # run; asks for 2-6 players
g++ -std=c++17 tests.cpp -o tests && ./tests           # build and run the tests
```