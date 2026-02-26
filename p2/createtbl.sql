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
    )
CREATE TABLE
    Consumers ( -- ISA Users
        uid INT PRIMARY KEY,
        dateOfBirth DATE NOT NULL CHECK (dateOfBirth <= CURRENT_DATE),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE -- if a user is deleted, their consumer profile is also deleted
    )
CREATE TABLE
    Publishers ( -- ISA Users
        uid INT PRIMARY KEY,
        rating DECIMAL(3, 1) DEFAULT 0.0 CHECK (
            rating <= 10.0
            AND rating >= 0.0
        ),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE
    )
CREATE TABLE
    AccountHistory (
        uid INT,
        historyID INT GENERATED ALWAYS AS IDENTITY,
        statusDate DATE NOT NULL CHECK (statusDate <= CURRENT_DATE),
        status SMALLINT NOT NULL,
        CONSTRAINT AccountHistory_statusCode CHECK (status IN (0, 1, 2)),
        PRIMARY KEY (uid, historyID),
        FOREIGN KEY (uid) REFERENCES Users (uid) ON DELETE CASCADE
    )
CREATE TABLE
    Wallets ( -- cannot handle Wallet - Consumer pairing, must be handled in front end
        walletID INT GENERATED ALWAYS AS IDENTITY,
        uid INT NOT NULL UNIQUE,
        balance DECIMAL(10, 2) NOT NULL DEFAULT 0.00 CHECK (balance >= 0.00),
        FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE,
        PRIMARY KEY (walletID)
    )
CREATE TABLE
    Deposits (
        depositID INT GENERATED ALWAYS AS IDENTITY,
        amount DECIMAL(10, 2) NOT NULL CHECK (amount > 0.00),
        paymentMethod SMALLINT NOT NULL, -- payment method tracked as enum
        date DATE NOT NULL CHECK (date <= CURRENT_DATE),
        uid INT NOT NULL,
        walletID FOREIGN KEY (uid) REFERENCES Consumers (uid) ON DELETE CASCADE,
        CONSTRAINT Deposits_paymentMethod CHECK (paymentMethod IN (0, 1, 2)), -- can add more payment methods as needed
        PRIMARY KEY (depositID)
    )