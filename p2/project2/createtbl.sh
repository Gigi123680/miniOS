#!/bin/bash
db2 connect to comp421
db2 -t -v < createtbl.sql 2>&1 | tee createtbl.log
