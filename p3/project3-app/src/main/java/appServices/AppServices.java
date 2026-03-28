package appServices;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.SQLException;
import java.util.Scanner;
import java.util.InputMismatchException;
import java.sql.ResultSet;

public class AppServices {
	Connection con;

	public AppServices(Connection con) {
		this.con = con;
	}

	/**
	 * Takes user input for username, game name, rating and review text, validates
	 * the input, and inserts a new review into the Reviews table.
	 */
	public void addUserReview() {
		Scanner scanner = new Scanner(System.in);
		System.out.print("Enter username (max 30 characters): ");
		String username = scanner.nextLine();
		while (username.length() > 30 || username.isEmpty() || !checkUserIsConsumer(username)) {
			System.out.print("Invalid username.\n Enter username again (max 30 characters): ");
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
		double rating = -1;
		while (rating < 0.0 || rating > 10.0) {
			System.out.print("Invalid rating.\n Enter rating again (0.0 to 10.0): ");
			try {
				rating = scanner.nextDouble();
				scanner.nextLine(); // Consume newline
			} catch (InputMismatchException e) {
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

		String sql = "INSERT INTO Reviews (username, gameID, rating, reviewText) VALUES (?, (SELECT gameID FROM Games WHERE gameName = ?), ?, ?)";
		PreparedStatement preparedStatement;
		try {
			preparedStatement = con.prepareStatement(sql);
			preparedStatement.setString(1, username);
			preparedStatement.setString(2, gameName);
			preparedStatement.setDouble(3, rating);
			if (reviewText != null) {
				preparedStatement.setString(4, reviewText);
			} else {
				preparedStatement.setNull(4, java.sql.Types.VARCHAR);
			}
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
						System.out.println("Generated reviewID: " + reviewID);
					}
				} catch (SQLException e) {
					System.out.println("Error retrieving generated reviewID: " + e.getMessage());
				}
			} else {
				System.out.println("Failed to add review. Please verify inputs.");
			}
		} catch (SQLException e) {
			System.out.println("Error executing SQL statement: " + e.getMessage());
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
