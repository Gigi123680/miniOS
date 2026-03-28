CREATE OR REPLACE PROCEDURE UpdateGameRatingsCursor()
LANGUAGE SQL
BEGIN
    DECLARE game_ID INT;
    DECLARE avgRating DECIMAL(3,1);
    DECLARE done INT DEFAULT 0;

    DECLARE game_cursor CURSOR FOR
        SELECT gameID
        FROM Games;

	-- if no more rows to fetch, done <- 1 for break condition
    DECLARE CONTINUE HANDLER FOR NOT FOUND
        SET done = 1;

    OPEN game_cursor;

    game_loop:
    LOOP
        FETCH game_cursor INTO game_ID;

        IF done = 1 THEN
            LEAVE game_loop;
        END IF;

        SELECT COALESCE(DECIMAL(AVG(r.rating), 3, 1), 0.0)
        INTO avgRating
        FROM Reviews r
        WHERE r.gameID = game_ID;

        UPDATE Games
        SET rating = avgRating
        WHERE gameID = game_ID;
    END LOOP;

    CLOSE game_cursor;
END



