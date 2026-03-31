package appServices;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.SQLException;
import java.util.Scanner;
import java.util.InputMismatchException;
import java.sql.ResultSet;
import java.sql.Statement;
import java.util.List;
import java.util.ArrayList;

public class AppServices {
	Connection con;
	Scanner scanner;

	public AppServices(Connection con, Scanner scanner) {
		this.con = con;
		this.scanner = scanner;
	}

	/**
	 * Takes user input for username, game name, rating and review text, validates
	 * the input, and inserts a new review into the Reviews table.
	 */
	public void addUserReview() {
		System.out.print("Enter username (max 30 characters): ");
		String username = scanner.nextLine();
		while (username.length() > 30 || username.isEmpty() || !checkUserIsConsumer(username)) {
			System.out.print("Invalid username.\nEnter username again (max 30 characters): ");
			username = scanner.nextLine();
		}
		int uid = getUserID(username);
		if (uid == -1) {
			throw new IllegalStateException("Cannot find existing user with username: " + username);
		}

		System.out.print("Enter game name (max 50 characters): ");
		String gameName = scanner.nextLine();
		while (gameName.length() > 50 || gameName.isEmpty() || !checkGameExists(gameName)) {
			System.out.print("Invalid game name.\n Enter game name again (max 50 characters):");
			gameName = scanner.nextLine();
		}
		int gameID = getGameID(gameName);
		if (gameID == -1) {
			throw new IllegalStateException("Cannot find existing game with name: " + gameName);
		}

		System.out.print("Enter rating (0.0 to 10.0): ");
		double rating;
		try {
			rating = scanner.nextDouble();
			scanner.nextLine(); // Consume newline
		} catch (Exception e) {
			rating = -1;
		}
		while (rating < 0.0 || rating > 10.0) {
			System.out.print("Invalid rating.\nEnter rating again (0.0 to 10.0): ");
			try {
				rating = scanner.nextDouble();
				scanner.nextLine(); // Consume newline
			} catch (Exception e) {
				scanner.nextLine(); // Consume invalid input
			}
		}

		System.out.println("Optionally(enter to skip), enter review text (one line, max 1000 characters): ");

		String reviewText = scanner.nextLine();
		if (reviewText.length() > 1000) {
			System.out.println("Review text exceeds 1000 characters, it will be truncated.");
			reviewText = reviewText.substring(0, 1000);
		}
		if (reviewText.isEmpty()) {
			reviewText = null; // Set to null if user skipped
		}

		String sql = "INSERT INTO Reviews (uid, gameID, rating, comment, date) VALUES (?, ?, ?, ?, ?)";
		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS);
			preparedStatement.setInt(1, uid);
			preparedStatement.setInt(2, gameID);
			preparedStatement.setDouble(3, rating);
			if (reviewText != null) {
				preparedStatement.setString(4, reviewText);
			} else {
				preparedStatement.setNull(4, java.sql.Types.VARCHAR);
			}
			preparedStatement.setDate(5, new java.sql.Date(System.currentTimeMillis()));
		} catch (SQLException e) {
			System.out.println("Error preparing SQL statement: " + e.getMessage());
			return;
		}
		try {
			int rowsAffected = preparedStatement.executeUpdate();
			if (rowsAffected > 0) {
				System.out.println("Review added successfully!");
				// get reviewID
				try (ResultSet generatedKeys = preparedStatement.getGeneratedKeys()) {
					if (generatedKeys.next()) {
						int reviewID = generatedKeys.getInt(1);
						System.out.println("Generated review with ID: " + reviewID);
					}
				} catch (SQLException e) {
					System.out.println("Error retrieving generated reviewID: " + e.getMessage());
				}
			} else {
				System.out.println("Failed to add review. Please verify inputs.");
			}
		} catch (SQLException e) {
			if ("23505".equals(e.getSQLState())) {
				System.out.println("You have already reviewed this game.");
			} else {
				System.out.println("Database error: " + e.getMessage());
			}
		}
	}

	/**
	 * takes user inputs as genres, search through games on genre attribute and return them
	 */
	public void browseGameByGenres(){
	List<String> genres = new ArrayList<>();
try {
    PreparedStatement ps = con.prepareStatement("SELECT genre_name FROM Genres");
    ResultSet rs = ps.executeQuery();
    System.out.println("Available Genres:");
    int i = 1;
    while (rs.next()) {
        String g = rs.getString("genre_name");
        genres.add(g);
        System.out.println(i + ". " + g);
        i++;
    }
} catch (SQLException e) {
    System.out.println("Error retrieving genres: " + e.getMessage());
    return;
}

System.out.print("Select a genre (enter number): ");
int choice = Integer.parseInt(scanner.nextLine().trim());
while (choice < 1 || choice > genres.size()) {
    System.out.print("Invalid choice. Enter a number between 1 and " + genres.size() + ": ");
    choice = Integer.parseInt(scanner.nextLine().trim());
}

String genre = genres.get(choice - 1);
    System.out.println("Here are all the games of genre " + genre + ":");

    //  query
    String sql = "SELECT g.gameName, g.price, g.discount " +
                 "FROM Games g JOIN GameHasGenres gh ON g.gameID = gh.gameID " +
                 "WHERE gh.genre_name = ?";
    
    // store results in a list
    List<String[]> games = new ArrayList<>();
    try {
        PreparedStatement ps = con.prepareStatement(sql);
        ps.setString(1, genre);
        ResultSet rs = ps.executeQuery();
        while (rs.next()) {
            String[] row = {
                rs.getString("gameName"),
                rs.getString("price"),
                rs.getString("discount")
            };
            games.add(row);
        }
    } catch (SQLException e) {
        System.out.println("Error retrieving games: " + e.getMessage());
        return;
    }

    //  print them out
    if (games.isEmpty()) {
        System.out.println("No games found for genre: " + genre);
    } else {
        for (String[] game : games) {
            System.out.println("- " + game[0] + 
                               " | Price: $" + game[1] + 
                               " | Discount: $" + game[2]);
        }
    }
}
/**
 * This applpication performs the action of buying a game.
 * More specically, this application finds the game the consumer is looking for,
 * add it to the consumer's inventory,
 * then remove the cost of that game from the consumer's wallet
 */
	public void purchaseGame() {
		//get and validate user
	System.out.print("Enter your username: ");
	String username = scanner.nextLine().trim();
	while (!checkUserExists(username) || !checkUserIsConsumer(username)) {
		if (!checkUserExists(username)) {
			System.out.print("User '" + username + "' does not exist. Enter username again: ");
		} else {
			System.out.print("User '" + username + "' is not a consumer account. Enter username again: ");
		}
		username = scanner.nextLine().trim();
	}

		//get and validate gamename
    System.out.print("Enter the game name you want to purchase: ");
    String gameName = scanner.nextLine().trim();

    int uid = getUserID(username);

    while (true) {
        if (!checkGameExists(gameName)) {
            System.out.print("Game '" + gameName + "' does not exist. Enter game name again: ");
            gameName = scanner.nextLine().trim();
            continue;
        }

        int gameID = getGameID(gameName);

        if (checkAlreadyOwns(uid, gameID)) {
            System.out.print("You already own '" + gameName + "'. Enter a different game name: ");
            gameName = scanner.nextLine().trim();
            continue;
        }

        break;  // game is valid and not already owned
    }

    int gameID = getGameID(gameName);

    //get the price and check balance
    double finalPrice = 0;
    try {
        String getPriceSQL = "SELECT price, discount FROM Games WHERE gameID = ?";


        PreparedStatement ps = con.prepareStatement(getPriceSQL);
        ps.setInt(1, gameID);
        ResultSet rs = ps.executeQuery();
        if (rs.next()) {
            double price = rs.getDouble("price");
            double discount = rs.getDouble("discount");
            finalPrice = rs.wasNull() ? price : price - discount;
        }
    } catch (SQLException e) {
        System.out.println("Error retrieving game price: " + e.getMessage());
        return;
    }

    double balance = 0;
    try {
        String getBalanceSQL = "SELECT balance FROM Consumers WHERE uid = ?";
        PreparedStatement ps = con.prepareStatement(getBalanceSQL);
        ps.setInt(1, uid);
        ResultSet rs = ps.executeQuery();
        if (rs.next()) {
            balance = rs.getDouble("balance");
        }
    } catch (SQLException e) {
        System.out.println("Error retrieving balance: " + e.getMessage());
        return;
    }

    if (balance < finalPrice) {
        System.out.printf("Insufficient balance.");
        return; 
    }

    try {
        con.setAutoCommit(false);

        // Insert into Purchases
        int purchaseID = -1;
        String insertPurchaseSQL = "INSERT INTO Purchases (amount, purchaseDate, uid) VALUES (?, CURRENT DATE, ?)";
        PreparedStatement ps1 = con.prepareStatement(insertPurchaseSQL, Statement.RETURN_GENERATED_KEYS);
        ps1.setDouble(1, finalPrice);
        ps1.setInt(2, uid);
        ps1.executeUpdate();
        ResultSet generatedKeys = ps1.getGeneratedKeys();
        if (generatedKeys.next()) {
            purchaseID = generatedKeys.getInt(1);
        } else {
            throw new SQLException("Failed to retrieve generated purchaseID.");
        }

        // Insert into PurchaseItems
        String insertPurchaseItemSQL = "INSERT INTO PurchaseItems (purchaseID, gameID) VALUES (?, ?)";
        PreparedStatement ps2 = con.prepareStatement(insertPurchaseItemSQL);
        ps2.setInt(1, purchaseID);
        ps2.setInt(2, gameID);
        ps2.executeUpdate();

        // Insert into Owns
        String insertOwnsSQL = "INSERT INTO Owns (uid, gameID, dateAdded, playtime, installed, favourited) " +
                               "VALUES (?, ?, CURRENT DATE, '00:00', FALSE, FALSE)";
        PreparedStatement ps3 = con.prepareStatement(insertOwnsSQL);
        ps3.setInt(1, uid);
        ps3.setInt(2, gameID);
        ps3.executeUpdate();

        // Update balance
        String updateBalanceSQL = "UPDATE Consumers SET balance = balance - ? WHERE uid = ?";
        PreparedStatement ps4 = con.prepareStatement(updateBalanceSQL);
        ps4.setDouble(1, finalPrice);
        ps4.setInt(2, uid);
        ps4.executeUpdate();

        con.commit();
        System.out.printf("Successfully purchased '%s' for $%.2f!%n", gameName, finalPrice);
        System.out.printf("Remaining balance: $%.2f%n", balance - finalPrice);

    } catch (SQLException e) {
        System.out.println("Purchase failed: " + e.getMessage());
        try {
            con.rollback();
            System.out.println("Transaction rolled back.");
        } catch (SQLException rollbackEx) {
            System.out.println("Rollback failed: " + rollbackEx.getMessage());
        }
    } finally {
        try {
            con.setAutoCommit(true);
        } catch (SQLException e) {
            System.out.println("Error restoring auto-commit: " + e.getMessage());
        }
    }
}

	public boolean checkAlreadyOwns(int uid, int gameID) {
    String sql = "SELECT uid FROM Owns WHERE uid = ? AND gameID = ?";

    try {
        PreparedStatement ps = con.prepareStatement(sql);
        ps.setInt(1, uid);
        ps.setInt(2, gameID);
        ResultSet rs = ps.executeQuery();
        return rs.next();
    } catch (SQLException e) {
        System.out.println("Error checking ownership: " + e.getMessage());
        return false;
    }
}

	
	public void viewGameLibrary() {
    System.out.print("Enter your username: ");
    String username = scanner.nextLine().trim();
    while (!checkUserExists(username) || !checkUserIsConsumer(username)) {
        if (!checkUserExists(username)) {
            System.out.print("User '" + username + "' does not exist. Enter username again: ");
        } else {
            System.out.print("User '" + username + "' is not a consumer. Enter username again: ");
        }
        username = scanner.nextLine().trim();
    }

    int uid = getUserID(username);
    if (uid == -1) {
        System.out.println("Error retrieving user. Please try again.");
        return;
    }

    String sql = "SELECT g.gameName, o.dateAdded, o.playtime, o.installed, o.favourited FROM Owns o JOIN Games g ON o.gameID = g.gameID WHERE o.uid = ?";
    List<String[]> library = new ArrayList<>();
    try {
        PreparedStatement ps = con.prepareStatement(sql);
        ps.setInt(1, uid);
        ResultSet rs = ps.executeQuery();
        while (rs.next()) {
            String[] row = {
                rs.getString("gameName"),
                rs.getString("dateAdded"),
                rs.getString("playtime"),
                rs.getBoolean("installed") ? "Yes" : "No",
                rs.getBoolean("favourited") ? "Yes" : "No"
            };
            library.add(row);
        }
    } catch (SQLException e) {
        System.out.println("Error retrieving library: " + e.getMessage());
        return;
    }

    if (library.isEmpty()) {
        System.out.println(username + " owns no games.");
    } else {
        System.out.println("Game Library for " + username + ":");
        System.out.println("----------------------------------------------------");
        for (String[] game : library) {
            System.out.println("- " + game[0] +
                               " | Added: " + game[1] +
                               " | Playtime: " + game[2] +
                               " | Installed: " + game[3] +
                               " | Favourited: " + game[4]);
        }
    }
}

public void depositFunds() {
    System.out.print("Enter your username: ");
    String username = scanner.nextLine().trim();
    while (!checkUserExists(username) || !checkUserIsConsumer(username)) {
        if (!checkUserExists(username)) {
            System.out.print("User '" + username + "' does not exist. Enter username again: ");
        } else {
            System.out.print("User '" + username + "' is not a consumer. Enter username again: ");
        }
        username = scanner.nextLine().trim();
    }

    int uid = getUserID(username);
    if (uid == -1) {
        System.out.println("Error retrieving user. Please try again.");
        return;
    }

    double amount = -1;
    while (amount <= 0) {
        try {
            System.out.print("Enter amount to deposit: $");
            amount = Double.parseDouble(scanner.nextLine().trim());
            if (amount <= 0) System.out.println("Amount must be greater than 0.");
        } catch (NumberFormatException e) {
            System.out.println("Please enter a valid number.");
        }
    }

    System.out.println("Select payment method:");
    System.out.println("0. Credit Card");
    System.out.println("1. Debit Card");
    System.out.println("2. PayPal");
    int paymentCode = -1;
    while (paymentCode < 0 || paymentCode > 2) {
        try {
            System.out.print("Enter choice: ");
            paymentCode = Integer.parseInt(scanner.nextLine().trim());
            if (paymentCode < 0 || paymentCode > 2) System.out.println("Invalid choice. Enter 0, 1, or 2.");
        } catch (NumberFormatException e) {
            System.out.println("Please enter a valid number.");
        }
    }

    try {
        con.setAutoCommit(false);

        String insertDepositSQL = "INSERT INTO Deposits (amount, paymentMethod, date, uid) VALUES (?, ?, CURRENT DATE, ?)";
        PreparedStatement ps1 = con.prepareStatement(insertDepositSQL);
        ps1.setDouble(1, amount);
        ps1.setInt(2, paymentCode);
        ps1.setInt(3, uid);
        ps1.executeUpdate();

        String updateBalanceSQL = "UPDATE Consumers SET balance = balance + ? WHERE uid = ?";
        PreparedStatement ps2 = con.prepareStatement(updateBalanceSQL);
        ps2.setDouble(1, amount);
        ps2.setInt(2, uid);
        ps2.executeUpdate();

        con.commit();
        System.out.printf("Successfully deposited $%.2f!%n", amount);

        String getBalanceSQL = "SELECT balance FROM Consumers WHERE uid = ?";
        PreparedStatement ps3 = con.prepareStatement(getBalanceSQL);
        ps3.setInt(1, uid);
        ResultSet rs = ps3.executeQuery();
        if (rs.next()) {
            System.out.printf("New balance: $%.2f%n", rs.getDouble("balance"));
        }

    } catch (SQLException e) {
        System.out.println("Deposit failed: " + e.getMessage());
        try {
            con.rollback();
            System.out.println("Transaction rolled back.");
        } catch (SQLException rollbackEx) {
            System.out.println("Rollback failed: " + rollbackEx.getMessage());
        }
    } finally {
        try {
            con.setAutoCommit(true);
        } catch (SQLException e) {
            System.out.println("Error restoring auto-commit: " + e.getMessage());
        }
    }
}


	public boolean checkGenreExist(String genre){
		String sql = "SELECT genre_name FROM Genres WHERE genre_name = ?";
		try {
    			PreparedStatement ps = con.prepareStatement(sql);
			ps.setString(1, genre);
			ResultSet rs = ps.executeQuery();
			return rs.next();
		} catch (SQLException e){
			System.out.println("Error chcking genre: " + e.getMessage());
			return false;
		}
	}

	public PreparedStatement prepareStatement(String sql) {
		try {
			PreparedStatement preparedStatement = con.prepareStatement(sql);
			return preparedStatement;
		} catch (SQLException e) {
			System.out.println("Error preparing SQL statement: " + e.getMessage());
			return null;
		}
	}

	public int getUserID(String username) {
		String sql = "SELECT uid FROM Users WHERE username = ?";
		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql);
			preparedStatement.setString(1, username);
			ResultSet resultSet = preparedStatement.executeQuery();
			if (resultSet.next()) {
				return resultSet.getInt("uid");
			}
		} catch (SQLException e) {
			System.out.println("Error executing SQL statement: " + e.getMessage());
		}
		return -1; // Return -1 if user not found or any error occurs
	}

	public int getGameID(String gameName) {
		String sql = "SELECT gameID FROM Games WHERE gameName = ?";
		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql);
			preparedStatement.setString(1, gameName);
			ResultSet resultSet = preparedStatement.executeQuery();
			if (resultSet.next()) {
				return resultSet.getInt("gameID");
			}
		} catch (SQLException e) {
			System.out.println("Error executing SQL statement: " + e.getMessage());
		}
		return -1; // Return -1 if game not found or any error occurs
	}

	public boolean checkUserIsConsumer(String username) {
		String sql = """
				SELECT COUNT(*) AS count
				FROM Users U
				JOIN Consumers C ON U.uid = C.uid
				WHERE U.username = ?
								""";

		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql);
			preparedStatement.setString(1, username);
			ResultSet resultSet = preparedStatement.executeQuery();
			if (resultSet.next()) {
				int count = resultSet.getInt("count");
				return count > 0;
			}
		} catch (SQLException e) {
			System.out.println("Error executing SQL statement: " + e.getMessage());
		}
		return false; // Default to false if any error occurs
	}

	public boolean checkGameExists(String gameName) {
		String sql = "SELECT COUNT(*) AS count FROM Games WHERE gameName = ?";
		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql);
			preparedStatement.setString(1, gameName);
			ResultSet resultSet = preparedStatement.executeQuery();
			if (resultSet.next()) {
				int count = resultSet.getInt("count");
				return count > 0;
			}
		} catch (SQLException e) {
			System.out.println("Error executing SQL statement: " + e.getMessage());
		}
		return false; // Default to false if any error occurs
	}


public boolean checkUserExists(String username) {
        String sql = "SELECT uid FROM Users WHERE username = ?";
        try {
            PreparedStatement ps = con.prepareStatement(sql);
            ps.setString(1, username);
            ResultSet rs = ps.executeQuery();
            return rs.next();
        } catch (SQLException e) {
            System.out.println("Error checking user: " + e.getMessage());
            return false;
        }
    }
}
