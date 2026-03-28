#!/bin/bash

mvn compile || exit 1

java -cp target/classes:lib/db2jcc4.jar Main
