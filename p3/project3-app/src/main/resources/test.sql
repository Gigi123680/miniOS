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
