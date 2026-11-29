# Round 96 independent measurement recovery

The original run 46253045397 stopped before compilation because the candidate
head was two commits from the base. The replacement ac9a6cf is a direct child
of 94ccde6, with the same final patch. Runs 46253491759 and 46253541270 skipped
it as a duplicate. Run 46253604598 bypassed the independent precheck via
endpoints_only and lacked calibration values. All historical reports remain.

For a candidate history failure, create a clean single-parent commit on the
declared base and submit a normal independent request with calibration and
retry_failed containing the original head, run_id, run_attempt and a reason.
The ledger links the new attempt to the original and retains the original row.
Successfully measured identical candidates on that base remain duplicates.
This recovery measures the existing candidate with hw3-flash-off and leaves
automatic integration disabled.
