CREATE OR REPLACE PROCEDURE UpdateGameRatingsCursor()
LANGUAGE SQL
BEGIN
    DECLARE v_gameID INT;
    DECLARE v_avgRating DECIMAL(3,1);
    DECLARE done INT DEFAULT 0;

    DECLARE game_cursor CURSOR FOR
        SELECT gameID
        FROM Games;

    DECLARE CONTINUE HANDLER FOR NOT FOUND
        SET done = 1;

    OPEN game_cursor;

    game_loop:
    LOOP
        FETCH game_cursor INTO v_gameID;

        IF done = 1 THEN
            LEAVE game_loop;
        END IF;

        SELECT COALESCE(DECIMAL(AVG(r.rating), 3, 1), 0.0)
        INTO v_avgRating
        FROM Reviews r
        WHERE r.gameID = v_gameID;

        UPDATE Games
        SET rating = v_avgRating
        WHERE gameID = v_gameID;
    END LOOP;

    CLOSE game_cursor;
END