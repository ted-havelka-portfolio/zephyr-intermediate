Iomico Zephyr Intermediate Course
Autumn 2026
Student Ted Havelka

# Lecture 8 - Unit Testing and Coverage Tools

This tagged commit holds the temp_alarm tests for l8-task1 and l8-task2, plus
the gcov reports generated for these two tagged commits.  Both sets of reports
are included with this readme.  The files are small in count and size.  They
will be here for comparative reference, even though the assignment only calls
for inclusion of the l8-task2 reports.

Coverage reports from twister-out/coverage, for tags l8-task1 and l8-task2 are
organized in the folders coverage-l8-task1 and coverage-l8-task2, along side
this readme.

While 100% test coverage is the goal, at time of writing this task submission
just misses the full coverage at 94.4% of lines covered.  There are three lines
in temp_alarm.c, function temp_alarm_check() which show as not covered.  These
lines execute when a call to sensor_channel_get() fails.

The final task in Natalia Pluta's unit testing presentation is especially
informative.  I haven't used gcov before, though I know what this tool is about.
The reports are simple, clear, and where needed detailed down to the lines of
code which we test.  With the specific un-tested lines highlighted, I expect it
will be fairly easy to identify where my tests miss some elements of the
specification.

Due to some very late nights of study I have essentially run out of steam.
For this, and for being a few hours past the submission deadline, I commit this
task as it stands, but with a good understanding of how to move forward and
reach the full test coverage.

- Ted
