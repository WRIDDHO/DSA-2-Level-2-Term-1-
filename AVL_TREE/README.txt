For problem 1
run and compile
1st comand-->g++ -O2 -std=c++17 -Wall -o avl_tree avl_tree_problem1.cpp
2nd comand->.\avl_tree.exe testcase_avl.txt output_avl.txt
3rd comand-->Compare-Object (Get-Content output_avl.txt) (Get-Content expected_output_avl.txt)

For Problem 2
comands for run
1.compile
g++ -O2 -std=c++17 -Wall -o interval_scheduler Intervalscheduler_problem2.cpp
2.Run the basic test
.\interval_scheduler.exe testcase_basic_interval.txt output_basic.txt
3. Check it against expected output
Compare-Object (Get-Content output_basic.txt) (Get-Content expected_output_interval_basic.txt)
4. Run the edge-case test
.\interval_scheduler.exe testcase_edge_interval.txt output_edge.txt
5. Check it
Compare-Object (Get-Content output_edge.txt) (Get-Content expected_output_interval_edge.txt)
6. Run the large test
.\interval_scheduler.exe testcase_large_interval.txt output_large.txt
Compare-Object (Get-Content output_large.txt) (Get-Content expected_output_interval_large.txt)

for regenerate timing_report.txt from scratch(after deleting privious)
"AVL" | Out-File timing_report.txt
.\avl_tree.exe testcase_avl.txt output_avl.txt | Out-File -Append timing_report.txt
"" | Out-File -Append timing_report.txt
"Interval Scheduler" | Out-File -Append timing_report.txt
.\interval_scheduler.exe testcase_large_interval.txt output_large.txt | Out-File -Append timing_report.txt
Get-Content timing_report.txt

for new run
delete this File
interval_scheduler.exe
output_avl.txt
output_basic
output_edge
output_large
timing_report