package appServices;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.SQLException;
import java.util.Scanner;
import java.util.InputMismatchException;
import java.sql.ResultSet;
import java.sql.Statement;
import java.util.list;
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
    System.out.println("Enter the genre you are interested in:");
    String genre = scanner.nextLine();
    while (genre.length() > 30 || genre.isEmpty() || !checkGenreExist(genre)) {
        System.out.print("Invalid genre.\nEnter genre again (max 30 characters): ");
        genre = scanner.nextLine();
    }
    System.out.println("Here are all the games of genre " + genre + ":");

    //  query
    String sql = "SELECT g.gameName, g.price, g.discount " +
                 "FROM Games g JOIN GameHasGenres gh ON g.gameID = gh.gameID " +
                 "WHERE gh.genre_name = ?";
    
    // store results in a list
    List<String[]> games = new ArrayList<>();
    try {
        PreparedStatement ps = db.prepareStatement(sql);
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

	public boolean checkGenreExist(String genre){
		String sql = """
				SELECT genre_name
				FROM Genres
				WHERE genre_name = ?
								""";
		PreparedStatement ps = con.preparedStatement(sql);
		if(ps == null) {
			return false;
		}
		try {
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

}
