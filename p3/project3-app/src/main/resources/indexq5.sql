CREATE INDEX idx_reviews_gameid
ON Reviews(gameID);

SELECT reviewID, uid, gameID, rating, comment, date
FROM Reviews
WHERE gameID = 1;