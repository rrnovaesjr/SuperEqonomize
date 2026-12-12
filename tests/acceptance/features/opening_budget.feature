Feature: Opening a budget document

  Scenario: Open an existing budget in SuperEqonomize
    Given a saved household budget
    When I open the household budget
    Then the window title identifies "Household.eqz" and "SuperEqonomize"
    And the accounts view shows these balances:
      | Account  | Balance    |
      | Checking | EUR 250.00 |
      | Savings  | EUR 75.00  |
