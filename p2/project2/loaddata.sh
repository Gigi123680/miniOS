#!/bin/bash
db2 connect to comp421
db2 -t -v < loaddata.sql 2>&1 | tee loaddata.log
