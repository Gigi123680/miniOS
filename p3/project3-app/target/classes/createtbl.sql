CREATE TABLE
    Users (
        uid INT GENERATED ALWAYS AS IDENTITY,
        country VARCHAR(30),
        nickname VARCHAR(20),
        username VARCHAR(30) NOT NULL UNIQUE,
        password VARCHAR(20) NOT NULL,
        description VARCHAR(255),
        creationDATE DATE NOT NULL,
        email VARCHAR(50) NOT NULL UNIQUE, -- email verification in front end
        curStatus SMALLINT NOT NULL DEFAULT 0, -- status tracked as enum
        CONSTRAINT Users_statusCode CHECK (curStatus IN (0, 1, 2)), -- can add more status codes as needed
        CONSTRAINT password_req CHECK (LENGTH (password) >= 8), -- more password requirements handled in front end
        PRIMARY KEY (uid)
    );

CREATE TABLE
    Consumers ( -- ISA Users
        uid INT NOT NULL PRIMARY KEY,
        dateOfBirth DATE NOT NULL,
        balance DECIMAL(10, 2) NOT NULL CHECK (balance >= 0.0),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE -- if a user is deleted, their consumer profile is also deleted
    );

CREATE TABLE
    Publishers ( -- ISA Users
        uid INT NOT NULL PRIMARY KEY,
        rating DECIMAL(3, 1) DEFAULT 0.0 CHECK (
            rating <= 10.0
            AND rating >= 0.0
        ),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE
    );

CREATE TABLE
    AccountHistory (
        uid INT NOT NULL,
        historyID INT GENERATED ALWAYS AS IDENTITY,
        statusDate DATE NOT NULL,
        status SMALLINT NOT NULL,
        CONSTRAINT AccountHistory_statusCode CHECK (status IN (0, 1, 2)),
        PRIMARY KEY (uid, historyID),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE
    );

CREATE TABLE
    Deposits (
        depositID INT GENERATED ALWAYS AS IDENTITY,
        amount DECIMAL(10, 2) NOT NULL CHECK (amount >= 0.00),
        paymentMethod SMALLINT NOT NULL, -- payment method tracked as enum
        date DATE NOT NULL,
        uid INT NOT NULL,
        CONSTRAINT Deposits_paymentMethod CHECK (paymentMethod IN (0, 1, 2)), -- can add more payment methods as needed
        PRIMARY KEY (depositID),
	FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE
    );

CREATE TABLE
    Games (
        gameID INT GENERATED ALWAYS AS IDENTITY,
	    gameName VARCHAR(50) NOT NULL UNIQUE,
        releaseDate DATE NOT NULL,
        price DECIMAL(10, 2) NOT NULL CHECK (price >= 0.00),
        discount DECIMAL(10, 2) CHECK (discount >= 0.00),
        rating DECIMAL(3, 1) CHECK (
            rating >= 0.0
            AND rating <= 10.0
        ), -- rating value with one decimal digit
        -- discount is a monetary amount not percentage
        sysRequirement VARCHAR(255),
        storageSize DECIMAL(10, 2) NOT NULL CHECK (storageSize >= 0.00),
        publisherID INT NOT NULL,
        FOREIGN KEY (publisherID) REFERENCES Publishers (uid) ON DELETE CASCADE,
        -- if a publisher is deleted, all their games are also deleted
        -- manage suspended/inactive publisher by changing their status instead of deleting
        PRIMARY KEY (gameID),
        CONSTRAINT Games_discountLimit CHECK (discount <= price) -- discount cannot exceed price
    );

CREATE TABLE
    Purchases (
        purchaseID INT GENERATED ALWAYS AS IDENTITY,
        amount DECIMAL(10, 2) NOT NULL CHECK (amount >= 0.00),
        purchaseDate DATE,
        uid INT NOT NULL,
        FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE,
        PRIMARY KEY (purchaseID)
    );

CREATE TABLE
    PurchaseItems (
        purchaseID INT NOT NULL,
        gameID INT NOT NULL,
        PRIMARY KEY (purchaseID, gameID),
        FOREIGN KEY (purchaseID) REFERENCES Purchases (purchaseID) ON DELETE CASCADE,
        FOREIGN KEY (gameID) REFERENCES Games (gameID) -- No cascading to keep track of purchase of deleted games
    );

CREATE TABLE
    Achievements (
        achievementname VARCHAR(50) NOT NULL, -- weak key
        gameID INT NOT NULL,
        description VARCHAR(255),
        completionPercentage DECIMAL(5, 2) CHECK (
            completionPercentage >= 0.00
            AND completionPercentage <= 100.00
        ), -- percentage value with two decimal digits
        PRIMARY KEY (achievementName, gameID),
        FOREIGN KEY (gameID) REFERENCES Games (gameID) ON DELETE CASCADE
    );

CREATE TABLE
    EarnedAchievement (
        achievementName VARCHAR(50) NOT NULL,
        gameID INT NOT NULL,
        uid INT NOT NULL,
        earnDate DATE NOT NULL,
        PRIMARY KEY (achievementName, gameID, uid),
        FOREIGN KEY (achievementName, gameID) REFERENCES Achievements (achievementName, gameID) ON DELETE CASCADE,
        FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE
    );

CREATE TABLE
    Genres (genre_name VARCHAR(30) NOT NULL PRIMARY KEY);

CREATE TABLE
    GameHasGenres (
        gameID INT NOT NULL,
        genre_name VARCHAR(30) NOT NULL,
        PRIMARY KEY (gameID, genre_name),
        FOREIGN KEY (gameID) REFERENCES Games (gameID) ON DELETE CASCADE,
        FOREIGN KEY (genre_name) REFERENCES Genres (genre_name) ON DELETE CASCADE
    );

CREATE TABLE
    Owns (
        uid INT NOT NULL,
        gameID INT NOT NULL,
        dateAdded DATE NOT NULL,
        playtime TIME DEFAULT '00:00' CHECK (playtime >= '00:00'),
        installed BOOLEAN NOT NULL DEFAULT FALSE,
        favourited BOOLEAN NOT NULL DEFAULT FALSE,
        PRIMARY KEY (uid, gameID),
        FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE,
        FOREIGN KEY (gameID) REFERENCES Games (gameID)
    );

CREATE TABLE
    Reviews (
        reviewID INT GENERATED ALWAYS AS IDENTITY,
        uid INT NOT NULL,
        gameID INT NOT NULL,
        rating DECIMAL(3, 1) CHECK (
            rating >= 0.0
            AND rating <= 10.0
        ), -- rating value with one decimal digit
        comment VARCHAR(1000),
        date DATE NOT NULL,
        PRIMARY KEY (reviewID),
        FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE,
        FOREIGN KEY (gameID) REFERENCES Games (gameID) ON DELETE CASCADE,
        CONSTRAINT Review_uniqueReview UNIQUE (uid, gameID)
        -- drop to enable multiple reviews per game per consumer
    );
