connect to comp421;
CREATE VIEW LOYALISTS AS
WITH BuyersData (purchaseDate, uid, email, gameID, price, discount) AS 
( 
SELECT P.purchaseDate, P.uid, U.email, G.gameID, G.price, G.discount
FROM Purchases P JOIN PurchaseItems PI ON P.purchaseID = PI.purchaseID JOIN Users U ON P.uid = U.uid JOIN Games G ON G.gameID = PI.gameID 
)
SELECT B.purchaseDate, B.uid, B.email, B.gameID, B.price
FROM BuyersData B 
WHERE B.uid NOT IN 
(SELECT B.uid
FROM BuyersData B WHERE B.discount != 0);
