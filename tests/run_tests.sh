#!/usr/bin/env bash
# Automated API tests. Usage: tests/run_tests.sh   (run from project root; builds nothing, starts its own server on port 8099)
PORT=8099; export DB_PATH=/tmp/test_attendance.db; rm -f $DB_PATH
./attendance $PORT >/dev/null 2>&1 & PID=$!; sleep 1; B=http://localhost:$PORT
PASS=0; FAIL=0; J=/tmp/jar_
t(){ # name, expected-substring, actual
  if [[ "$3" == *"$2"* ]]; then PASS=$((PASS+1)); echo "  PASS  $1"; else FAIL=$((FAIL+1)); echo "  FAIL  $1  (expected '$2', got '${3:0:120}')"; fi; }
call(){ jar=$1; shift; curl -s -b $J$jar -c $J$jar -H 'Content-Type: application/json' "$@"; }
login(){ call $1 -X POST $B/api/login -d "{\"username\":\"$2\",\"password\":\"$3\"}"; }
echo "== Authentication"
t "admin login"            '"role":"admin"'   "$(login a admin admin123)"
t "wrong password rejected" 'Invalid'         "$(login x admin nope)"
t "teacher login"          '"role":"teacher"' "$(login t emp-001 pass1234)"
t "student login"          '"role":"student"' "$(login s sp25-bed-064 pass1234)"
t "no session -> 401"      'Please log in'    "$(curl -s $B/api/students)"
echo "== Role-based access"
t "student cannot list students" 'Not allowed'  "$(call s $B/api/students)"
t "student cannot add course"    'Admin only'   "$(call s -X POST $B/api/courses -d '{"code":"X1","name":"X","credits":3}')"
t "teacher cannot add student"   'Admin only'   "$(call t -X POST $B/api/students -d '{"name":"A"}')"
echo "== Students CRUD"
R=$(call a -X POST $B/api/students -d '{"name":"Test Student","email":"test@x.com","dept":"CS","semester":"2","phone":"0300-1"}')
t "create student"          '"login":"stu-0009"' "$R"
t "duplicate email blocked" 'Duplicate'     "$(call a -X POST $B/api/students -d '{"name":"Dup","email":"test@x.com","dept":"CS","semester":"2"}')"
t "invalid email rejected"  'valid email'   "$(call a -X POST $B/api/students -d '{"name":"Bad","email":"nope","dept":"CS","semester":"2"}')"
t "invalid semester"        'between 1 and 8' "$(call a -X POST $B/api/students -d '{"name":"Bad","email":"b@x.com","dept":"CS","semester":"12"}')"
t "update student"          '{}'            "$(call a -X PUT $B/api/students/9 -d '{"name":"Test Renamed","email":"test@x.com","dept":"CS","semester":"3"}')"
t "read updated student"    'Test Renamed'  "$(call a $B/api/students/9)"
t "new student can log in"  '"role":"student"' "$(login n stu-0009 pass1234)"
t "delete student"          '{}'            "$(call a -X DELETE $B/api/students/9)"
t "deleted student is gone" 'Not found'     "$(call a $B/api/students/9)"
t "deleted user cannot log in" 'Invalid'    "$(login n stu-0009 pass1234)"
echo "== Teachers & courses"
t "create teacher"   '"login":"emp-004"' "$(call a -X POST $B/api/teachers -d '{"name":"Dr. New","email":"new@c.pk","dept":"CS"}')"
t "create course"    '"id":5'            "$(call a -X POST $B/api/courses -d '{"code":"CS999","name":"Test Course","credits":"3","teacher_id":"4"}')"
t "duplicate course code" 'Duplicate'    "$(call a -X POST $B/api/courses -d '{"code":"CS999","name":"Again","credits":"3"}')"
t "bad credits"      'Credits'           "$(call a -X POST $B/api/courses -d '{"code":"Z1","name":"Z","credits":"9"}')"
t "enroll students"  '{}'                "$(call a -X PUT $B/api/courses/5/students -d '{"ids":"1,2,3"}')"
t "enrollment stored" '"student_id":3'   "$(call a $B/api/courses/5/students)"
t "teacher sees only own courses" 'CS101' "$(call t $B/api/courses)"
t "teacher list excludes others"  'false' "$(call t $B/api/courses | grep -q MT201 && echo true || echo false)"
t "delete course"    '{}'                "$(call a -X DELETE $B/api/courses/5)"
echo "== Scheduling & conflict detection"
t "room conflict blocked"    'classroom is already booked' "$(call a -X POST $B/api/schedules -d '{"course_id":"2","day":"Monday","start_time":"09:30","end_time":"10:00","room":"A-101"}')"
t "teacher conflict blocked" 'teacher or course'           "$(call a -X POST $B/api/schedules -d '{"course_id":"4","day":"Monday","start_time":"10:00","end_time":"11:00","room":"Z-9"}')"
t "end before start"         'End time must be after'      "$(call a -X POST $B/api/schedules -d '{"course_id":"2","day":"Monday","start_time":"12:00","end_time":"11:00","room":"Z-9"}')"
t "valid slot accepted"      '"id":9'                      "$(call a -X POST $B/api/schedules -d '{"course_id":"2","day":"Saturday","start_time":"10:00","end_time":"11:00","room":"Z-9"}')"
t "back-to-back allowed"     '"id":10'                     "$(call a -X POST $B/api/schedules -d '{"course_id":"2","day":"Saturday","start_time":"11:00","end_time":"12:00","room":"Z-9"}')"
t "student sees own timetable" 'Programming'               "$(call s $B/api/schedules)"
echo "== Attendance"
T=$(date +%F)
t "load sheet"             'student_no'      "$(call t "$B/api/attendance?course=1&date=$T")"
t "teacher mark attendance" '"saved":2'      "$(call t -X POST $B/api/attendance -d "{\"course\":\"1\",\"date\":\"$T\",\"records\":\"1:P,3:A\"}")"
t "re-mark updates, no duplicate" '"saved":2' "$(call t -X POST $B/api/attendance -d "{\"course\":\"1\",\"date\":\"$T\",\"records\":\"1:A,3:A\"}")"
t "only one row per student/day" '1'         "$(call s $B/api/attendance/history | grep -o "\"date\":\"$T\",\"code\":\"CS101\"" | wc -l | tr -d ' ')"
t "re-mark changed the status"   '"status":"A"' "$(call s $B/api/attendance/history | grep -o "\"date\":\"$T\",\"code\":\"CS101\"[^}]*")"
t "future date rejected"   'future'          "$(call t -X POST $B/api/attendance -d '{"course":"1","date":"2099-01-01","records":"1:P"}')"
t "invalid date rejected"  'valid date'      "$(call t -X POST $B/api/attendance -d '{"course":"1","date":"2026-02-30","records":"1:P"}')"
t "invalid status"         'P or A'          "$(call t -X POST $B/api/attendance -d "{\"course\":\"1\",\"date\":\"$T\",\"records\":\"1:X\"}")"
t "non-enrolled student"   'not enrolled'    "$(call t -X POST $B/api/attendance -d "{\"course\":\"1\",\"date\":\"$T\",\"records\":\"2:P\"}")"
t "teacher blocked from other course" 'own courses' "$(call t -X POST $B/api/attendance -d "{\"course\":\"2\",\"date\":\"$T\",\"records\":\"1:P\"}")"
t "student cannot mark"    'Not allowed'     "$(call s -X POST $B/api/attendance -d "{\"course\":\"1\",\"date\":\"$T\",\"records\":\"1:P\"}")"
t "student history"        '"status"'        "$(call s $B/api/attendance/history)"
echo "== Reports & dashboard"
t "report has percentages" '"pct"'           "$(call a $B/api/reports/summary)"
t "student report limited to self" 'false'   "$(call s $B/api/reports/summary | grep -q 'SP25-BED-012' && echo true || echo false)"
t "CSV export header"      'Student ID,Name' "$(call a $B/api/reports/export.csv)"
t "CSV flags low attendance" 'LOW'           "$(call a $B/api/reports/export.csv)"
t "dashboard stats"        '"students":8'    "$(call a $B/api/dashboard)"
t "dashboard admin only"   'Admin only'      "$(call t $B/api/dashboard)"
t "activity log recorded"  'saved attendance' "$(call a $B/api/dashboard)"
echo "== Persistence"
kill $PID; sleep 0.5; ./attendance $PORT >/dev/null 2>&1 & PID=$!; sleep 1
login a admin admin123 >/dev/null
t "data survives restart"  '"students":8'    "$(call a $B/api/dashboard)"
t "teacher survives restart" 'Dr. New'       "$(call a $B/api/teachers)"
kill $PID; rm -f $DB_PATH
echo; echo "RESULT: $PASS passed, $FAIL failed"; [ $FAIL -eq 0 ]
