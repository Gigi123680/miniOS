CREATE OR REPLACE TRIGGER Ban2Suspensions
AFTER INSERT ON AccountHistory
REFERENCING NEW AS N
FOR EACH ROW
BEGIN ATOMIC
    IF N.status = 1 AND
       (SELECT COUNT(*)
        FROM AccountHistory
        WHERE uid = N.uid AND status = 1) >= 2
    THEN
        UPDATE Users
        SET curStatus = 2
        WHERE uid = N.uid;
    END IF;
END
@