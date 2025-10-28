To compile: g++ Lamport_clock.cpp -o lamport

To execute: ./lamport < jp.txt

Sample Input:

begin process p1
send p2 m1
print abc
print def
end process

begin process p2
print x1
recv p1 m1
print x2
send p1 m2
print x3
end process

Output for the Sample Input:

sent p1 m1 p2 (1)
printed p2 x1 (1)
printed p1 abc (2)
received p2 m1 p1 (2)
printed p1 def (3)
printed p2 x2 (3)
sent p2 m2 p1 (4)
printed p2 x3 (5)
message m2 (p2 -> p1) not delivered