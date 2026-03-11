#!/bin/bash

db2 CONNECT TO COMP421;
db2 -t -v < droptbl.sql 2>&1 | tee droptbl.log
